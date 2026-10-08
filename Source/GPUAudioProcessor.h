#pragma once
#include <JuceHeader.h>

#include "Utilities.h"
#include "ComputeShaderProgram.h"
#include "GPUMemory.h"
#include "SyncBuffer.h"

#include "glm/glm.hpp"

constexpr unsigned int GPU_NUM_WORKGROUPS = GPU_BUFFER_SIZE / GPU_WARP;

enum DSPUnit
{
    rmsComputerUnit,
    partialPeakFinderUnit,
    gainApplierUnit,
    highPassFilterUnit,
    butterfliesUnit,
    fftPreparationUnit,
    complexMagnitudeComputerUnit,
    bufferSummerUnit,
    bmsComputerUnit

};

enum GainApplierType : unsigned int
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

    //Questo va rinominato in "peakfinder" perchè magnitude vuol dire un'altra cosa
    void magnitudeComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int magnitudeIndex, const unsigned int reverseMagnitudeIndex);

    void rmsComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int rmsIndex);
    void fftComputer(const unsigned int srcBufferIndex, const unsigned int destBufferIndex);
    void bmsComputer(const unsigned int srcBufferIndex, const unsigned int magBufferIndex, const unsigned int corrAndSigmaBufferIndex);

    void releaseResources();

    bool copyNewBufferToGPUMemory(SyncBuffer& buf, unsigned int bufferIndex);

private:
    void addUnit(DSPUnit name, const std::string& filepath);
    void bind(DSPUnit shaderName);
    void compute(const unsigned int xGroupsize = 1, const unsigned int yGroupsize = 1, const unsigned int zGroupsize = 1);

    void computeFFT(const unsigned int srcBufferIndex);
    void computeComplexMagnitude(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, bool mono = false, bool normalizedToDB = false);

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

    //Set uniforms
    void setUniform(const std::string& name, float f0);
    void setUniform(const std::string& name, unsigned int i0);
    /*void setUniform1i(const std::string& name, int i0);
    void setUniform2f(const std::string& name, float f0, float f1);
    void setUniform2ui(const std::string& name, unsigned int i0, unsigned int i1);
    void setUniform3ui(const std::string& name, unsigned int i0, unsigned int i1, unsigned int i2);
    void setUniform4ui(const std::string& name, unsigned int i0, unsigned int i1, unsigned int i2, unsigned int i3);
    void setUniform4f(const std::string& name, float f0, float f1, float f2, float f3);
    void setUniformMat4f(const std::string& name, const glm::mat4& matrix);*/

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GPUAudioProcessor);


};