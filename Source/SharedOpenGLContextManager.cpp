#include "SharedOpenGLContextManager.h"

#include "PluginParameters.h"

SharedOpenGLContextManager::SharedOpenGLContextManager(const OpenGLContext* additionalContext, const GPUMemory* mem)
	: sharedMemory(mem)
{
	if (additionalContext) {
		sharedContext.setNativeSharedContext(additionalContext->getRawContext());
	}

	setOpaque(true);
}

SharedOpenGLContextManager::~SharedOpenGLContextManager()
{
	//Le sottoclassi devono chiamare shutdownBeforeDeleting() nei loro distruttori
	jassert(dynamic_cast<SharedOpenGLContextManager*>(this) && !sharedContext.isAttached());

	shutdownBeforeDeleting();
}

const OpenGLContext& SharedOpenGLContextManager::getContext()
{
	return sharedContext;
}

void SharedOpenGLContextManager::startOpenGL()
{
	sharedContext.setRenderer(this);
	sharedContext.setComponentPaintingEnabled(true);
	sharedContext.setContinuousRepainting(true);
	sharedContext.attachTo(*this);
}

void SharedOpenGLContextManager::parentSizeChanged()
{
	setBoundsRelative(0.0f, 0.0f, 1.0f, 1.0f);
}

void SharedOpenGLContextManager::shutdownBeforeDeleting()
{
	sharedContext.detach();
}

double SharedOpenGLContextManager::getGLFps() noexcept
{
	unsigned int ms = Time::getMillisecondCounter();
	fps = 1000.0 * (double)frameCount / (double)(ms - millicounter);
	frameCount = 0;
	millicounter = ms;
	return fps;
}

void SharedOpenGLContextManager::newOpenGLContextCreated()
{
	if (sharedMemory)
	{
		sharedMemory->rebindSSBOBases();
	}

	gl::glEnable(gl::GL_BLEND);
	gl::glBlendFunc(gl::GL_SRC_ALPHA, gl::GL_ONE_MINUS_SRC_ALPHA);

	//glComponents
	glComponents.clear();
	getGlComponents(*this);

	for (auto glcomp : glComponents)
	{
		glcomp->reallocateGPUResources();
		glcomp->setGlOwner(this);
	}

	initialised.set(prepare());
}

void SharedOpenGLContextManager::renderOpenGL()
{
	if (!initialised.get()) { return; }

	OpenGLHelpers::clear(Parameters::BACKGROUNDCOLOR);

	for (auto c : glComponents)
	{
		c->renderQuad();
	}

	frameCount++;

}

void SharedOpenGLContextManager::openGLContextClosing()
{

	initialised.set(false);

	for (auto c : glComponents)
	{
		c->freeGPUResources();
	}

	free();

}

void SharedOpenGLContextManager::getGlComponents(Component& comp)
{
	if (auto glcomp = dynamic_cast<SharedContextOpenGLComponent*>(&comp))
	{
		glComponents.add(glcomp);
	}

	for (auto c : comp.getChildren())
	{
		if (c)
		{
			getGlComponents(*c);
		}
	}
}
