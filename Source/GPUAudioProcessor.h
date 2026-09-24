#pragma once
#include <JuceHeader.h>

#include "Utilities.h"
#include "ComputeShaderProgram.h"
#include "GPUMemory.h"
#include "PluginProcessor.h"

#include "glm/glm.hpp"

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

enum DSPUnit
{
    rmsComputerUnit,
    partialPeakFinderUnit,
    gainApplierUnit,
    highPassFilterUnit,
    butterfliesUnit,
    fftPreparationUnit,
    fftMagnitudeComputerUnit

};

class GPUAudioProcessor
{
public:

    GPUAudioProcessor(MultiMeterAudioProcessor& p);

    bool initialize();

    bool shouldProcessAudio();

    void highPassFilter(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int lastSampleIndex);
    void gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const float gain);
    void gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int featureIndex);
    void magnitudeComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int magnitudeIndex, const unsigned int reverseMagnitudeIndex);
    void rmsComputer(const unsigned int srcBufferIndex, const unsigned int rmsIndex, const float alpha);
    void fftComputer(const unsigned int srcBufferIndex, const unsigned int destBufferIndex);

    void reset();

    void copyBufferToGPUMemory();

private:
    void addUnit(DSPUnit name, const std::string& filepath);
    void bind(DSPUnit shaderName);
    void compute(unsigned int xGroupsize, unsigned int yGroupsize, unsigned int zGroupsize);

    void generateTwiddleFactors();

    struct CDouble {
        double real = 0.0;
        double imag = 0.0;
    };

    bool initialized = true;

    std::unordered_map<DSPUnit, std::unique_ptr<ComputeShaderProgram>> shaders;
    ComputeShaderProgram* boundShader = nullptr;

    GPUMemory memoryManager;
    MultiMeterAudioProcessor& processor;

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