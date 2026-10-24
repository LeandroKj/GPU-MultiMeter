#include "RDWindow.h"

SharedOpenGLContextManager::SharedOpenGLContextManager(const OpenGLContext* ctx, const GPUMemory* mem)
	: lock("dsp-render-lock")
	, sharedMemory(mem)
{
	if (ctx) {
		sharedContext.setNativeSharedContext(ctx->getRawContext());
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

void SharedOpenGLContextManager::newOpenGLContextCreated()
{
	InterProcessLock::ScopedLockType GLLock(lock);

	if (sharedMemory)
	{
		sharedMemory->rebindSSBOBases();
	}

	gl::glEnable(gl::GL_BLEND);
	gl::glBlendFunc(gl::GL_SRC_ALPHA, gl::GL_ONE_MINUS_SRC_ALPHA);

	//Components
	glComponents.clear();
	for (auto child : getChildren())
	{
		if (auto c = dynamic_cast<SharedContextOpenGLComponent*>(child))
		{
			glComponents.push_back(c);
			c->reallocateGPUResources();
		}
	}

	initialised.set(prepare());
}

void SharedOpenGLContextManager::renderOpenGL()
{
	InterProcessLock::ScopedLockType GLLock(lock);

	if (!initialised.get()) { return; }

	OpenGLHelpers::clear(Colours::transparentBlack);

	for (auto c : glComponents)
	{
		jassert(c);
		c->renderQuad();
	}
}

void SharedOpenGLContextManager::openGLContextClosing()
{
	InterProcessLock::ScopedLockType GLLock(lock);

	initialised.set(false);

	for (auto c : glComponents)
	{
		jassert(c);
		c->freeGPUResources();
	}

	free();

}

FullScreenableWindow::FullScreenableWindow(const String& name)
	: DocumentWindow(name, Colours::aliceblue, TitleBarButtons::allButtons)
{
	setContentOwned(&content, false);
}

void FullScreenableWindow::closeButtonPressed()
{
	//rdComponent.openGLContextClosing();
	delete this;
}

void FullScreenableWindow::maximiseButtonPressed()
{
	addKeyListener(this);
	Desktop::getInstance().setKioskModeComponent(this);
}

bool FullScreenableWindow::keyPressed(const KeyPress& key, Component* originatingComponent)
{
	if (key.isCurrentlyDown() && key.getKeyCode() == KeyPress::escapeKey)
	{
		Desktop::getInstance().setKioskModeComponent(nullptr);
	}
	return true;
}

RDWindow::RDWindow(GPUContext gpu)
	: FullScreenableWindow("Audio reactive reaction-diffusion")
	, contextOwner(gpu)
{
	content.addAndMakeVisible(contextOwner);

	setResizable(true, true);

	setSize(800, 800);

	setVisible(true);

}

RDWindow::RDMainComponent::RDMainComponent(GPUContext gpu)
	: SharedOpenGLContextManager(&gpu.ctx, &gpu.mem)
	, waveComponent("Waveform.frag")
{
	addAndMakeVisible(rdComponent);
	addAndMakeVisible(waveComponent);

	startOpenGL();
}

RDWindow::RDMainComponent::~RDMainComponent()
{
	shutdownBeforeDeleting();
}

void RDWindow::RDMainComponent::resized()
{
	waveComponent.setBoundsRelative(0.0f, 0.0f, 1.0f, 0.25f);
}
