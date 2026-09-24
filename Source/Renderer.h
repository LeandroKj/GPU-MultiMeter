#pragma once

#include <JuceHeader.h>

#include "ComputeShaderProgram.h"
#include "SSBO.h"
#include "PluginProcessor.h"
#include "DSPManager.h"

#include "Utilities.h"

#define FPS 60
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

class MultiMeterRenderer
    : public OpenGLRenderer
{

public:
    MultiMeterRenderer(MultiMeterAudioProcessor& p);

    ~MultiMeterRenderer();

    void newOpenGLContextCreated() override;
    void renderOpenGL() override;
    void openGLContextClosing() override;
    void updateDPIScaleFactor();

    static void drawErrorPage(NormalizedCorners corners, Colour color = juce::Colours::red);
    static void clear();

private:

    void copyBufferToGPUMemory(const SyncInfo& info);
    void drawFps();

    MultiMeterAudioProcessor& processor;

    DSPManager dspManager;

    float fps = 1.0f;
    uint32 lastSnap = 0;
    uint64 frames = 0;

    Atomic<bool> initialised = false;

};