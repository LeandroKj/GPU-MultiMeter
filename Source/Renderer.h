#pragma once

#include <JuceHeader.h>

#include "ComputeShaderProgram.h"
#include "SSBO.h"
#include "GPUAudioProcessor.h"
#include "SyncBuffer.h"
#include "GPUMemory.h"
#include "RDSimulation.h"
#include "GLThread.h"

#include "Utilities.h"

#define FPS 60.0f
#define RT 0.25f

struct NormalizedCorners
{
    float L;
    float R;
    float U;
    float D;

    NormalizedCorners(float l = 0.0f, float u = 0.0f, float r = 0.0f, float d = 0.0f)
        : L(l)
        , U(u)
        , R(r)
        , D(d)
    {}
};

enum StereoFeaturesIndex
{
    rms,
    postHpRms,
    hpLastSample
};

class MultiMeterRenderer
    : public OpenGLRenderer
    , private Timer
    , private ChangeListener
{

public:
    MultiMeterRenderer(SyncBuffer& buf);

    ~MultiMeterRenderer();

    void newOpenGLContextCreated() override;
    void renderOpenGL() override;
    void openGLContextClosing() override;
    void updateDPIScaleFactor();

    static void drawErrorPage(NormalizedCorners corners, Colour color = juce::Colours::red);
    static void clear();

private:

    void timerCallback() override;
    void changeListenerCallback(ChangeBroadcaster* source) override;

    void processNewBlock();

    void drawFps();
    void drawNewFrame();

    GPUAudioProcessor dspManager;
    GPUMemory gpuMemory;
    RDSimulator rdSimulator;

    OpenGLContext* currentContext = nullptr;
    InterProcessLock lock;

    float fps = 1.0f;
    uint32 lastSnap = 0;
    uint64 frames = 0;
    Atomic<bool> shouldUpdateGrid = false;

    Atomic<bool> initialised = false;

};