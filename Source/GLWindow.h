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

class GPUMemoryManager
{
public:
    static unsigned int addSSBO(const unsigned int sizeInFourBytesBlocks, const bool isAudioSource);
    static bool bindAudioSource();
    static void reset();
private:

    static unsigned int bindingsCount;
    static int audioSourceBinding;
    static std::vector<std::unique_ptr<SSBO<float>>> SSBOs;

    GPUMemoryManager() = delete;
};


struct NormalizedCorners
{
    float L = 0.0f;
    float R = 0.0f;
    float U = 0.0f;
    float D = 0.0f;
};

class Meter
{

public:
    Meter(const OpenGLContext& context, const std::string& vertexFilepath, const std::string& fragmentFilepath);
    ~Meter();

    virtual void draw();
    void setSize(float w, float h);
    void setNormalizedPosition(float x, float y);
    void updateDPIScaleFactor();

private:

    void updateNormalizationMatrix();
    inline void drawQuad(const NormalizedCorners corn);

    float size[2] = { 0.0f, 0.0f };
    float DPIScaleFactor = 1.0f;
    NormalizedCorners corners;
    dsp::Matrix<float> normMatrix = dsp::Matrix<float>(3,3);

    OpenGLShaderProgram screenShaderProgram;
    Component* parentComponent = nullptr;

};

class MeterManager
{
public:
    static void addMeter(const std::string& vertexFilepath, const std::string& fragmentFilepath
                        , float normX, float normY
                        , float width, float height);
    static void updateDPIScaleFactor();
    static void reset();
    static void draw();
    static void setContext(OpenGLContext* context);
private:

    static OpenGLContext* contextPtr;
    static std::vector<std::unique_ptr<Meter>> meters;

    MeterManager() = delete;
};

class DSPManager
{
    //DSP units:
    // 1. Filtro high-pass (readonly uint u_SrcBufferIndex, uint u_DestBufferIndex)
    // 2. GainApplier (readonly uint u_SrcBufferIndex, uint u_DestBufferIndex, readonly float u_Gain)
    // 2. GainApplier (readonly uint u_SrcBufferIndex, uint u_DestBufferIndex, readonly uint u_FeatureIndex = -1)
    // 3. Magnitude computer (readonly uint u_SrcBufferIndex, readonly uint u_DestIndex)
    // 4. Rms computer (readonly uint u_SrcBufferIndex, readonly uint u_DestIndex)
    
public:
    static bool initialize();

    static void highPassFilter(const unsigned int srcBufferIndex, const unsigned int destBufferIndex);
    static void gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const float gain);
    static void gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int featureIndex);
    static void magnitudeComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int magnitudeIndex, const unsigned int reverseMagnitudeIndex);
    static void rmsComputer(const unsigned int srcBufferIndex, const unsigned int rmsIndex, const float alpha);

    static void reset();

private:
    static bool addUnit(std::shared_ptr<ComputeShaderProgram>& ptr, const std::string& filepath);

    static std::shared_ptr<ComputeShaderProgram> rmsComputerUnit;
    static std::shared_ptr<ComputeShaderProgram> partialPeakFinderUnit;
    static std::shared_ptr<ComputeShaderProgram> gainApplierUnit;
    static std::shared_ptr<ComputeShaderProgram> highPassFilterUnit;

    DSPManager() = delete;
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

private:

    void clear();
    void copyBufferToGPUMemory(const MultiMeterAudioProcessor::SyncInfo& info);
    void drawErrorPage();

    //Compute shaders
    std::unique_ptr<ComputeShaderProgram> rmsComputer;
    std::unique_ptr<ComputeShaderProgram> partialLocalPeakFinder;
    std::unique_ptr<ComputeShaderProgram> envelopeDivider;
    std::unique_ptr<ComputeShaderProgram> highPassFilter;

    MultiMeterAudioProcessor& processor;

    float wframeCount = 0.0f;//temp
    float rframeCount = 0.0f;//temp

    Atomic<bool> initialised = false;

};