#include "SharedOpenGLContextManager.h"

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

void SharedOpenGLContextManager::receiveAudio()
{

	if (initialised.get()) {

		shouldProcessAudio.set(true);

	}

}

void SharedOpenGLContextManager::parentSizeChanged()
{
	setBoundsRelative(0.0f, 0.0f, 1.0f, 1.0f);
}

void SharedOpenGLContextManager::shutdownBeforeDeleting()
{
	sharedContext.detach();
}

void SharedOpenGLContextManager::newOpenGLContextCreated()
{
	if (sharedMemory)
	{
		sharedMemory->rebindSSBOBases();
	}

	gl::glEnable(gl::GL_BLEND);
	gl::glBlendFunc(gl::GL_SRC_ALPHA, gl::GL_ONE_MINUS_SRC_ALPHA);

	//Components
	glComponents.clear();
	for (auto c : getChildren())
	{
		if (auto glcomp = dynamic_cast<SharedContextOpenGLComponent*>(c))
		{
			glComponents.add(glcomp);
			glcomp->reallocateGPUResources();
		}
	}

	initialised.set(prepare());
}

void SharedOpenGLContextManager::renderOpenGL()
{
	if (!initialised.get()) { return; }

	if (shouldProcessAudio.compareAndSetBool(false, true))
	{
		availableAudioCallback();
	}

	OpenGLHelpers::clear(Colours::aqua);

	for (auto c : glComponents)
	{
		c->renderQuad();
	}

}

void SharedOpenGLContextManager::openGLContextClosing()
{

	initialised.set(false);

	for (auto c : glComponents)
	{
		if (c->getProperties()["owned"])
		{
			c->reallocateGPUResources();
		}
	}

	free();

}