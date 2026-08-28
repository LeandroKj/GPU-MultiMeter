#pragma once

#include <JuceHeader.h>

#include "Shaders.h"
#include "SSBO.h"
#include "PluginProcessor.h"

#ifndef GPU_BUFFER_SIZE
    #define GPU_BUFFER_SIZE (512)
#endif

#ifndef GPU_BUFFER_SIZE_BYTES
    #define GPU_BUFFER_SIZE_BYTES (sizeof(float) * GPU_BUFFER_SIZE)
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

#define FPS 60
#define RT 0.25f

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

private:

    void clear();
    void copyBufferToGPUMemory(const SyncInfo& info);
    void drawErrorPage();

    MultiMeterAudioProcessor& processor;

    float wframeCount = 0.0f;//temp
    float rframeCount = 0.0f;//temp

    Atomic<bool> initialised = false;

};