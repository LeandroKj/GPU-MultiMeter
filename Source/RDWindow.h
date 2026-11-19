#pragma once

#include <JuceHeader.h>

#include "RDComponent.h"
#include "GPUMemory.h"
#include "SharedOpenGLContextManager.h"

struct GPUContext
{
	const OpenGLContext& ctx;
	const GPUMemory& mem;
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

	RDWindow(GPUContext gpu, AudioProcessorValueTreeState& apvts);

private:

	//Context owner
	class RDMainComponent
		: public SharedOpenGLContextManager
	{
	public:
		RDMainComponent(GPUContext gpu, AudioProcessorValueTreeState& apvts);
		~RDMainComponent();

		void resized() override;
	private:
		RDComponent rdComponent;
	};

	RDMainComponent contextOwner;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RDWindow);
};
