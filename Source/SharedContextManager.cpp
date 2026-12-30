#include "SharedContextManager.h"

#include "PluginParameters.h"

SharedContextManager::SharedContextManager(const OpenGLContext* additionalContext, const GPUMemory* mem)
	: sharedMemory(mem)
{
	if (additionalContext) {
		sharedContext.setNativeSharedContext(additionalContext->getRawContext());
	}

	setOpaque(true);
}

SharedContextManager::~SharedContextManager()
{
	//Le sottoclassi devono chiamare shutdownBeforeDeleting() nei loro distruttori
	jassert(dynamic_cast<SharedContextManager*>(this) && !sharedContext.isAttached());

	shutdownBeforeDeleting();
}

const OpenGLContext& SharedContextManager::getContext()
{
	return sharedContext;
}

void SharedContextManager::startOpenGL()
{
	sharedContext.setRenderer(this);
	sharedContext.setComponentPaintingEnabled(true);
	sharedContext.setContinuousRepainting(true);
	sharedContext.attachTo(*this);
}

void SharedContextManager::parentSizeChanged()
{
	setBoundsRelative(0.0f, 0.0f, 1.0f, 1.0f);
}

void SharedContextManager::shutdownBeforeDeleting()
{
	sharedContext.detach();
}

double SharedContextManager::getGLFps() noexcept
{
	unsigned int ms = Time::getMillisecondCounter();
	fps = 1000.0 * (double)frameCount / (double)(ms - millicounter);
	frameCount = 0;
	millicounter = ms;
	return fps;
}

void SharedContextManager::newOpenGLContextCreated()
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

void SharedContextManager::renderOpenGL()
{
	if (!initialised.get()) { return; }

	OpenGLHelpers::clear(Parameters::BACKGROUNDCOLOR);

	for (auto c : glComponents)
	{
		c->renderQuad();
	}

	frameCount++;

}

void SharedContextManager::openGLContextClosing()
{

	initialised.set(false);

	for (auto c : glComponents)
	{
		c->freeGPUResources();
	}

	free();

}

void SharedContextManager::getGlComponents(Component& comp)
{
	if (auto glcomp = dynamic_cast<OpenGLComponent*>(&comp))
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
