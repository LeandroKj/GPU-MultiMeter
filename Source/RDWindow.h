#pragma once

#include <JuceHeader.h>

#include "RDComponent.h"
#include "GPUMemory.h"

struct GPUContext
{
	const OpenGLContext& ctx;
	const GPUMemory& mem;
};

class SharedOpenGLContextManager
	: private OpenGLRenderer
	, public Component
{

public:

	const OpenGLContext& getContext();

	void parentSizeChanged() override;

	void startOpenGL();

protected:

	SharedOpenGLContextManager(const OpenGLContext* ctx = nullptr, const GPUMemory* mem = nullptr);
	virtual ~SharedOpenGLContextManager();

	virtual bool prepare() { return true; }
	virtual void free() {}

	void shutdownBeforeDeleting();

	std::vector<SharedContextOpenGLComponent*> glComponents;

	OpenGLContext sharedContext;

	InterProcessLock lock;

	virtual void paint(Graphics& g) override {};

private:
	//OpenGLRenderer
	void newOpenGLContextCreated()	override final;
	void renderOpenGL()				override final;
	void openGLContextClosing()		override final;

	const GPUMemory* sharedMemory = nullptr;

	Atomic<bool> initialised = false;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SharedOpenGLContextManager);
};

class FullScreenableWindow
	: public DocumentWindow
	, private KeyListener
{
public:

	FullScreenableWindow(const String& name);

	void closeButtonPressed() override;
	void maximiseButtonPressed() override;

	bool keyPressed(const KeyPress& key, Component* originatingComponent) override;

protected:

	Component content;
};

class RDWindow final
	: public FullScreenableWindow
{

public:

	RDWindow(GPUContext gpu);

private:

	//Context owner
	class RDMainComponent
		: public SharedOpenGLContextManager
	{
	public:
		RDMainComponent(GPUContext gpu);
		~RDMainComponent();

		void resized() override;
	private:
		RDComponent rdComponent;
		SharedContextOpenGLComponent waveComponent;
	};

	RDMainComponent contextOwner;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RDWindow);
};
