#pragma once
#include <JuceHeader.h>

#include "Utilities.h"
#include "ComputeShaderProgram.h"
#include "SyncBuffer.h"

constexpr unsigned int GPU_NUM_WORKGROUPS = GPU_BUFFER_SIZE / GPU_WARP;

class OpenGLAudioProcessor
{
public:
    OpenGLAudioProcessor(SyncBuffer& buf);

    bool prepareToPlay(OpenGLContext& ctx);
    static std::vector<double> generateTwiddleFactors();
    void releaseResources();

    void highPassFilter(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int lastSampleIndex);
    void gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const float gain);
    void gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int featureIndex);
    void lr2ms(const unsigned int srcBufferIndex, const unsigned int destBufferIndex);
    void buffersMultiplier(const unsigned int src1BufferIndex, const unsigned int src2BufferIndex, const unsigned int destBufferIndex, bool divide = false);

    //Questo va rinominato in "peakfinder" perchè magnitude vuol dire un'altra cosa
    void magnitudeComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int magnitudeIndex, const unsigned int reverseMagnitudeIndex);

    void rmsComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int rmsIndex);
    void fftComputer(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, bool normalize = false);
    void bmsComputer(const unsigned int srcBufferIndex, const unsigned int separatedMagnitudesBufferIndex, const unsigned int mixedMagnitudesBufferIndex, const unsigned int corrAndSigmaBufferIndex);


private:

    static enum DSPUnit
    {
        nullUnit,
        rmsComputerUnit,
        partialPeakFinderUnit,
        gainApplierUnit,
        highPassFilterUnit,
        butterfliesUnit,
        fftPreparationUnit,
        complexMagnitudeComputerUnit,
        bufferSummerUnit,
        bmsComputerUnit,
        lr2msUnit

    };

    static enum GainApplierType : unsigned int
    {
        simpleFloat =           1u << 0,
        feature =               1u << 1,
        perSample =             1u << 2,
        reciprocalPerSample =   1u << 3,
        sumSecondSource =       1u << 4
    };

    SyncBuffer& syncBuf;

    OpenGLContext* context = nullptr;
    Atomic<bool> initialised = false;

    void addUnit(DSPUnit name, const std::string& filepath);
    std::unordered_map<DSPUnit, std::unique_ptr<ComputeShaderProgram>> shaders;
    void bind(DSPUnit shaderName);
    DSPUnit boundShader = nullUnit;

    void bindGain(
        const unsigned int srcBufferIndex,
        const unsigned int destBufferIndex
    );

    //Set uniforms
    void setUniform(const std::string& name, float f0);
    void setUniform(const std::string& name, unsigned int i0);

    void computeFFT(const unsigned int srcBufferIndex);
    void computeComplexMagnitude(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, bool mono = false, bool normalizedToDB = false);

    void compute(const unsigned int xGroupsize = 1, const unsigned int yGroupsize = 1, const unsigned int zGroupsize = 1) const;

    ComputeShaderProgram* getUnit(DSPUnit shaderName);


    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OpenGLAudioProcessor);
};

//class GPUAudioEngine
//{
//public:
//
//    GPUAudioEngine() = default;
//
//    bool initialize();
//
//    void releaseResources();
//
//private:
//
//    void addUnit(DSPUnit name, const std::string& filepath);
//    Atomic<bool> initialized = false;
//
//    std::unordered_map<DSPUnit, std::unique_ptr<ComputeShaderProgram>> shaders;
//
//    DSPUnit boundShader = nullUnit;
//
//    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GPUAudioEngine);
//
//
//};
//
//class ComputeShaderDSPFunctions
//{
//
//public:
//
//    ComputeShaderDSPFunctions(GPUAudioEngine& eng);
//
//    static std::vector<double> generateTwiddleFactors();
//
//    void highPassFilter(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int lastSampleIndex);
//    void gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const float gain);
//    void gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int featureIndex);
//    void buffersMultiplier(const unsigned int src1BufferIndex, const unsigned int src2BufferIndex, const unsigned int destBufferIndex, bool divide = false);
//
//    //Questo va rinominato in "peakfinder" perchè magnitude vuol dire un'altra cosa
//    void magnitudeComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int magnitudeIndex, const unsigned int reverseMagnitudeIndex);
//
//    void rmsComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int rmsIndex);
//    void fftComputer(const unsigned int srcBufferIndex, const unsigned int destBufferIndex);
//    void bmsComputer(const unsigned int srcBufferIndex, const unsigned int magBufferIndex, const unsigned int corrAndSigmaBufferIndex);
//
//private:
//
//    void bind(DSPUnit shaderName);
//
//    //Set uniforms
//    void setUniform(const std::string& name, float f0);
//    void setUniform(const std::string& name, unsigned int i0);
//
//    void computeFFT(const unsigned int srcBufferIndex);
//    void computeComplexMagnitude(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, bool mono = false, bool normalizedToDB = false);
//
//    void bindGain(
//        const unsigned int srcBufferIndex,
//        const unsigned int destBufferIndex
//    );
//
//    void compute(const unsigned int xGroupsize = 1, const unsigned int yGroupsize = 1, const unsigned int zGroupsize = 1) const;
//
//    ComputeShaderProgram* getUnit(DSPUnit shaderName);
//    GPUAudioEngine& engine;
//};