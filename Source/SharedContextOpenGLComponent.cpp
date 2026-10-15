#include "SharedContextOpenGLComponent.h"

using namespace juce::gl;

SharedContextOpenGLComponent::~SharedContextOpenGLComponent()
{
    //openGLContextClosing();
}

void SharedContextOpenGLComponent::updateDPIScaleFactor()
{
	//if (!initialised.get()) { return; }

	MeterManager::updateDPIScaleFactor();
}

void SharedContextOpenGLComponent::newOpenGLContextCreated()
{
    initialised.set(initialise());
}

void SharedContextOpenGLComponent::renderOpenGL()
{
    if (!initialised.get())
    {
        drawErrorPage();
        return;
    }

    render();

}

void SharedContextOpenGLComponent::openGLContextClosing()
{
    initialised.set(false);
    shutdown();
}

void SharedContextOpenGLComponent::drawErrorPage()
{
    glBegin(GL_LINES);
    glColor3f(1.0f, 0.0f, 0.0f);
    glVertex2f(-1.0f, -1.0f);
    glVertex2f(1.0f, 1.0f);
    glVertex2f(-1.0f, 1.0f);
    glVertex2f(1.0f, -1.0f);
    glEnd();
}

void SharedContextOpenGLComponent::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
    glClearColor(1.0f, 0.5f, 0.5f, 1.0f);
}

void SharedContextOpenGLComponent::drawFps()
{
    auto snap = Time::getMillisecondCounter();
    fps = 1000.0f / (float)(snap - lastSnap);
    lastSnap = snap;

    glBegin(GL_LINES);

    for (float y = 0.0f; y < 1.0f; y += 0.1f)
    {
        glVertex2f(0.90f, y);
        glVertex2f(0.95f, y);
    }

    glVertex2f(0.920f, (fps / 10000.0f));
    glVertex2f(0.920f, 0.0f);
    glVertex2f(0.925f, (fps / 1000.0f));
    glVertex2f(0.925f, 0.0f);
    glVertex2f(0.930f, (fps / 100.0f));
    glVertex2f(0.930f, 0.0f);

    glVertex2f(0.915f, 480.0f / (float)GPU_BUFFER_SIZE);
    glVertex2f(0.935f, 480.0f / (float)GPU_BUFFER_SIZE);

    glEnd();
}

void SharedContextOpenGLComponent::drawNewFrame()
{
    clear();

    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(-1.0f, -1.0f);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(-1.0f, 1.0f);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(1.0f, 1.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(1.0f, -1.0f);
    glEnd();
}

OpenGLAudioManager::OpenGLAudioManager(SyncBuffer& buf)
    : syncBuf(buf)
    , lock("render-dsp-lock")
{}

OpenGLAudioManager::~OpenGLAudioManager()
{
    syncBuf.removeChangeListener(this);
}

OpenGLContext& OpenGLAudioManager::getContext()
{
    //Finchè questa funzione viene chiamata in prepare(), process() o release(), è garantito che restituisca un oggetto valido
    jassert(context == nullptr);
    return *context;
}

void OpenGLAudioManager::changeListenerCallback(ChangeBroadcaster* source)
{
    if (auto buf = dynamic_cast<SyncBuffer*>(source))
    {
        if (context == nullptr || !context->isAttached()) return;

        context->executeOnGLThread([this](OpenGLContext& ctx) {

            InterProcessLock::ScopedLockType GLLock(lock);

            if (!initialised.get()) { return; }

            if (copyAudioToGPUMemory(0)) {

                process();

            }

        }, false);
    }
}

bool OpenGLAudioManager::copyAudioToGPUMemory(unsigned int bufferIndex)
{
    if (auto audioData = syncBuf.getNextBuffer())
    {
        unsigned int offset = 2 * GPU_BUFFER_SIZE_BYTES * bufferIndex;
        return      gpuMemory.fillSSBO(SSBOName::audio, offset, GPU_BUFFER_SIZE_BYTES, audioData[0])
            && gpuMemory.fillSSBO(SSBOName::audio, offset + GPU_BUFFER_SIZE_BYTES, GPU_BUFFER_SIZE_BYTES, audioData[1]);
    }

    return false;
}

bool OpenGLAudioManager::prepareToPlay(OpenGLContext& ctx)
{
    InterProcessLock::ScopedLockType GLLock(lock);

    if (ctx.isActive())
    {
        context = &ctx;
        initialised.set(prepare());

        if (initialised.get())
        {
            const MessageManagerLock lk;
            syncBuf.addChangeListener(this);
            return true;
        }
    }

    return false;
}

void OpenGLAudioManager::releaseResources()
{
    InterProcessLock::ScopedLockType GLLock(lock);

    //devono stare all'inizio
    initialised.set(false);

    {
        const MessageManagerLock lk;
        syncBuf.removeChangeListener(this);
    }

    dspManager.releaseResources();

    gpuMemory.releaseResources();

    release();
}
