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

class GPUMeter
{

public:
    GPUMeter(const OpenGLContext& context, const std::string& vertexFilepath, const std::string& fragmentFilepath);
    ~GPUMeter();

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

class GPUMetersManager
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
    static std::vector<std::unique_ptr<GPUMeter>> meters;

    GPUMetersManager() = delete;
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