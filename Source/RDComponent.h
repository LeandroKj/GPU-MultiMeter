#pragma once

#include <JuceHeader.h>

#include "ComputeShaderProgram.h"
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

class RDComponent
    : public OpenGLAppComponent
    , private Timer
    , private ChangeListener
{

public:
    RDComponent(SyncBuffer& buf);

    ~RDComponent();

    void initialise() override;
    void render() override;
    void shutdown() override;
    void updateDPIScaleFactor();

    static void drawErrorPage(NormalizedCorners corners, Colour color = juce::Colours::red);
    static void clear();

private:

    void timerCallback() override;
    void changeListenerCallback(ChangeBroadcaster* source) override;
    bool copyAudioToGPUMemory(unsigned int bufferIndex);

    void drawFps();
    void drawNewFrame();

    GPUAudioProcessor dspManager;
    GPUMemory gpuMemory;
    RDSimulator rdSimulator;
    SyncBuffer& syncBuf;

    std::unique_ptr<OpenGLShaderProgram> gridDisplayer;

    InterProcessLock lock;

    float fps = 1.0f;
    uint32 lastSnap = 0;
    uint64 frames = 0;
    Atomic<bool> shouldUpdateGrid = false;

    Atomic<bool> initialised = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RDComponent);

};