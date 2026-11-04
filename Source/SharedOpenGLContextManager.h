#pragma once

#include <JuceHeader.h>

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

	void receiveAudio();

protected:
	SharedOpenGLContextManager(const OpenGLContext* additionalContext = nullptr, const GPUMemory* mem = nullptr);
	virtual ~SharedOpenGLContextManager();

	virtual bool prepare() { return true; }
	virtual void availableAudioCallback() {};
	virtual void free() {}

	void shutdownBeforeDeleting();

	OpenGLContext sharedContext;

	virtual void paint(Graphics& g) override {};

private:
	//OpenGLRenderer
	void newOpenGLContextCreated()	override final;
	void renderOpenGL()				override final;
	void openGLContextClosing()		override final;

	const GPUMemory* sharedMemory = nullptr;

	Array<SharedContextOpenGLComponent*> glComponents;

	Atomic<bool> initialised = false;
	Atomic<bool> shouldProcessAudio = false;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SharedOpenGLContextManager);
};