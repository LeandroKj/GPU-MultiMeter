#pragma once

#include <JuceHeader.h>

#include "Utilities.h"
#include "GPUMemory.h"
#include "SharedContextOpenGLComponent.h"

class SharedOpenGLContextManager
	: private OpenGLRenderer
	, public Component
{

public:
	const OpenGLContext& getContext();

	virtual void parentSizeChanged() override;

	void startOpenGL();

protected:
	SharedOpenGLContextManager(const OpenGLContext* additionalContext = nullptr, const GPUMemory* mem = nullptr);
	virtual ~SharedOpenGLContextManager();

	virtual bool prepare() { return true; }
	virtual void free() {}

	void shutdownBeforeDeleting();

	OpenGLContext sharedContext;

	virtual void paint(Graphics& g) override {};

	double getGLFps() noexcept;

private:
	//OpenGLRenderer
	void newOpenGLContextCreated()	override final;
	void renderOpenGL()				override final;
	void openGLContextClosing()		override final;

	void getGlComponents(Component& comp);

	const GPUMemory* sharedMemory = nullptr;

	Array<SharedContextOpenGLComponent*> glComponents;

	Atomic<bool> initialised = false;
	Atomic<bool> shouldProcessAudio = false;

	unsigned int frameCount = 0;
	double fps = 1.0f;
	unsigned int millicounter = Time::getMillisecondCounter();

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SharedOpenGLContextManager);
};