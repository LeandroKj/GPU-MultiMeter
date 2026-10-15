#pragma once

#include <JuceHeader.h>

#include "GPUAudioProcessor.h"
#include "GPUMemory.h"
#include "SyncBuffer.h"
#include "MetersManager.h"

class SharedContextOpenGLComponent
	: public OpenGLRenderer
    , public Component
{
public:
    SharedContextOpenGLComponent() = default;
    ~SharedContextOpenGLComponent();

    void updateDPIScaleFactor();

    void newOpenGLContextCreated() override final;
    void renderOpenGL() override final;
    void openGLContextClosing() override final;

protected:
    void clear();
    void drawFps();
    void drawNewFrame();

    virtual bool initialise() = 0;
    virtual void render() = 0;
    virtual void shutdown() = 0;

private:
    void drawErrorPage();
    float fps = 1.0f;
    uint32 lastSnap = 0;
    Atomic<bool> initialised = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SharedContextOpenGLComponent);

};

class OpenGLAudioManager
    : private ChangeListener
{
public:
    OpenGLAudioManager(SyncBuffer& buf);
    ~OpenGLAudioManager();

    virtual bool prepareToPlay(OpenGLContext& ctx) final;
    virtual void releaseResources() final;

protected:

    virtual bool prepare() = 0;
    virtual void process() = 0;
    virtual void release() = 0;

    InterProcessLock lock;

    GPUAudioProcessor dspManager;
    GPUMemory gpuMemory;
    SyncBuffer& syncBuf;

    OpenGLContext& getContext();

private:
    void changeListenerCallback(ChangeBroadcaster* source) override;
    bool copyAudioToGPUMemory(unsigned int bufferIndex);

    OpenGLContext* context = nullptr;
    Atomic<bool> initialised = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OpenGLAudioManager);
};
