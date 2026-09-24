#pragma once

#include <JuceHeader.h>

class EditorThread
	: public Thread
{
public:

	EditorThread(OpenGLContext& ctx);


private:

	void run() override;
	OpenGLContext& context;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EditorThread);
};