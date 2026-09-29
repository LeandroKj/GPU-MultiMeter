#include "GLThread.h"

GLThread::GLThread(OpenGLContext& ctx)
	: Thread("Multimeter GL helper thread")
	, context(ctx)
{}

void GLThread::run()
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

		context.executeOnGLThread([](OpenGLContext& ctx) {

			ctx.triggerRepaint();

		}, true);

	}

}
