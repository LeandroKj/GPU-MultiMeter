#pragma once

#include <JuceHeader.h>

#include "ComputeShaderProgram.h"
#include "SSBO.h"
#include "GPUAudioProcessor.h"
#include "SyncBuffer.h"
#include "GPUMemory.h"
#include "RDSimulation.h"
#include "GLThread.h"
#include "Meter.h"

#include "Utilities.h"

#define RT 0.25f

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

    void drawFps();
    void drawNewFrame();

    GPUAudioProcessor dspManager;
    GPUMemory gpuMemory;
    RDSimulator rdSimulator;
    SyncBuffer& syncBuf;

    std::unique_ptr<Meter> gridDisplayer;

    OpenGLContext* currentContext = nullptr;
    InterProcessLock lock;

    float fps = 1.0f;
    uint32 lastSnap = 0;
    uint64 frames = 0;
    Atomic<bool> shouldUpdateGrid = false;

    Atomic<bool> initialised = false;

};