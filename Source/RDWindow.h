#pragma once

#include <JuceHeader.h>
#include "RDComponent.h"
#include "SyncBuffer.h"

class RDWindow
	: public DocumentWindow
	, private KeyListener
{

public:

	RDWindow(SyncBuffer& buf);
	~RDWindow();

	void closeButtonPressed() override;
	void maximiseButtonPressed() override;

	bool keyPressed(const KeyPress& key, Component* originatingComponent) override;

private:

	RDComponent rdComponent;

	OpenGLContext sharedContext;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RDWindow);
};
