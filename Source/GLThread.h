#pragma once

#include <JuceHeader.h>

class GLThread
	: public Thread
{
public:

	GLThread(OpenGLContext& ctx);


private:

	void run() override;
	OpenGLContext& context;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GLThread);
};