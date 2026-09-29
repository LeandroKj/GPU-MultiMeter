#pragma once
#include <JuceHeader.h>

#include "Utilities.h"
#include "ComputeShaderProgram.h"
#include "GPUMemory.h"
#include "SyncBuffer.h"

#include "glm/glm.hpp"

#ifndef GPU_WARP
#define GPU_WARP (32u)
#endif

#ifndef GPU_NUM_WORKGROUPS
#define GPU_NUM_WORKGROUPS (GPU_BUFFER_SIZE / GPU_WARP)
#endif

enum DSPUnit
{
    rmsComputerUnit,
    partialPeakFinderUnit,
    gainApplierUnit,
    highPassFilterUnit,
    butterfliesUnit,
    fftPreparationUnit,
    fftMagnitudeComputerUnit,
    bufferSummerUnit

};

enum GainApplierType
{
    simpleFloat         = 1u << 0,
    feature             = 1u << 1,
    perSample           = 1u << 2,
    reciprocalPerSample = 1u << 3
};

class GPUAudioProcessor
{
public:

    GPUAudioProcessor(SyncBuffer& buf, GPUMemory& memory);

    bool initialize();

    void highPassFilter(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int lastSampleIndex);
    void gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const float gain);
    void gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int featureIndex);
    void buffersMultiplier(const unsigned int src1BufferIndex, const unsigned int src2BufferIndex, const unsigned int destBufferIndex, bool divide = false);
    void magnitudeComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int magnitudeIndex, const unsigned int reverseMagnitudeIndex);
    void rmsComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int rmsIndex);
    void fftComputer(const unsigned int srcBufferIndex, const unsigned int destBufferIndex);

    void releaseResources();

    bool copyNewBufferToGPUMemory(unsigned int bufferIndex);

private:
    void addUnit(DSPUnit name, const std::string& filepath);
    void bind(DSPUnit shaderName);
    void compute(const unsigned int xGroupsize, const unsigned int yGroupsize, const unsigned int zGroupsize);

    void bindGain(  
                    const unsigned int srcBufferIndex,
                    const unsigned int destBufferIndex
    );

    void generateTwiddleFactors();

    struct CDouble {
        double real = 0.0;
        double imag = 0.0;
    };

    bool initialized = true;

    std::unordered_map<DSPUnit, std::unique_ptr<ComputeShaderProgram>> shaders;
    ComputeShaderProgram* boundShader = nullptr;

    GPUMemory& memoryManager;
    SyncBuffer& syncBuffer;

    //Set uniforms
    void setUniform1f(const std::string& name, float f0);
    void setUniform1i(const std::string& name, int i0);
    void setUniform1ui(const std::string& name, unsigned int i0);
    /*void setUniform2f(const std::string& name, float f0, float f1);
    void setUniform2ui(const std::string& name, unsigned int i0, unsigned int i1);
    void setUniform3ui(const std::string& name, unsigned int i0, unsigned int i1, unsigned int i2);
    void setUniform4ui(const std::string& name, unsigned int i0, unsigned int i1, unsigned int i2, unsigned int i3);
    void setUniform4f(const std::string& name, float f0, float f1, float f2, float f3);
    void setUniformMat4f(const std::string& name, const glm::mat4& matrix);*/

    int getUniformLocation(const std::string& name);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GPUAudioProcessor);


};