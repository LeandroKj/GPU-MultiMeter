#include "EditorThread.h"

EditorThread::EditorThread(OpenGLContext& ctx)
	: Thread("Multimeter editor runner")
	, context(ctx)
{}

void EditorThread::run()
{
	/*auto editor = context.getTargetComponent();
		context.makeActive();
		context.detach();
		context.setRenderer(nullptr);
		context.attachTo(*editor);*/

	while (!threadShouldExit())
	{
		if (!context.isAttached()) {
			wait(10);
			continue;
		}

		context.executeOnGLThread([](OpenGLContext&) {

			using namespace juce::gl;

			glClearColor(0.2f, 0.4f, 0.6f, 1.0f);
			glClear(gl::GL_COLOR_BUFFER_BIT);

		}, true);

		context.triggerRepaint();

	}

}
