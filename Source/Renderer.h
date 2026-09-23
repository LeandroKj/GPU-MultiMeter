#pragma once

#include <JuceHeader.h>

#include "Shaders.h"
#include "SSBO.h"
#include "PluginProcessor.h"

#ifndef LOG2_GPU_BUFFER_SIZE
    #define LOG2_GPU_BUFFER_SIZE (9u)
#endif

#ifndef GPU_BUFFER_SIZE
    #define GPU_BUFFER_SIZE ( 1 << LOG2_GPU_BUFFER_SIZE)
#endif

#ifndef GPU_BUFFER_SIZE_BYTES
    #define GPU_BUFFER_SIZE_BYTES ((unsigned int)sizeof(float) * GPU_BUFFER_SIZE)
#endif

#ifndef GPU_NUM_WORKGROUPS
    #define GPU_NUM_WORKGROUPS (GPU_BUFFER_SIZE / 32u)
#endif

#ifndef RMS_INDEX
    #define RMS_INDEX 0u
#endif

#ifndef MAGNITUDE_INDEX
    #define MAGNITUDE_INDEX 1u
#endif

#ifndef INV_MAGNITUDE_INDEX
    #define INV_MAGNITUDE_INDEX 2u
#endif

#ifndef LAST_SAMPLE_INDEX
#define LAST_SAMPLE_INDEX 3u
#endif

#ifndef POST_HP_MAGNITUDE_INDEX
#define POST_HP_MAGNITUDE_INDEX 4u
#endif

#ifndef POST_HP_INV_MAGNITUDE_INDEX
#define POST_HP_INV_MAGNITUDE_INDEX 5u
#endif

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
    , public HighResolutionTimer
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

    void hiResTimerCallback() override;

    MultiMeterAudioProcessor& processor;

    OpenGLContext* currentContext = nullptr;

    float fps = 1.0f;
    uint32 lastSnap = 0;
    uint64 frames = 0;

    Atomic<bool> initialised = false;

};