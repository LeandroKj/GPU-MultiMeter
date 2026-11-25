#pragma once
#include <JuceHeader.h>

#include "ComputeShaderProgram.h"

class OpenGLAudioEngine
{
public:

    OpenGLAudioEngine() = default;

    bool prepareToPlay(unsigned int log2ofblocksize);
    void releaseResources();

    void setSmoothingAlpha(float alpha);
    void setDBRange(float floor, float ceiling);

    void highPassFilter(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int lastSampleIndex);
    void gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const float gain);
    void gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int featureIndex);
    void lr2ms(const unsigned int srcBufferIndex, const unsigned int destBufferIndex);
    void buffersMultiplier(const unsigned int src1BufferIndex, const unsigned int src2BufferIndex, const unsigned int destBufferIndex, bool divide = false);
    void toNormalizedDB(const unsigned int srcBufferIndex, const unsigned int destBufferIndex);

    //Questo va rinominato in "peakfinder" perchè magnitude vuol dire un'altra cosa
    void magnitudeComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int magnitudeIndex, const unsigned int reverseMagnitudeIndex);

    void rmsComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int rmsIndex);
    void fftComputer(const unsigned int srcBufferIndex, const unsigned int destBufferIndex);
    void bmsComputer(const unsigned int srcBufferIndex, const unsigned int separatedMagnitudesBufferIndex, const unsigned int mixedMagnitudesBufferIndex, const unsigned int corrAndSigmaBufferIndex);
    void bufferSmoother(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, bool isAlreadyDB = false);


private:

    enum GainApplierType : unsigned int
    {
        simpleFloat =           1u << 0,
        feature =               1u << 1,
        perSample =             1u << 2,
        reciprocalPerSample =   1u << 3,
        sumSecondSource =       1u << 4
    };

    enum DSPUnit
    {
        partialPeakFinderUnit,
        gainApplierUnit,
        highPassFilterUnit,
        butterfliesUnit,
        fftPreparationUnit,
        complexMagnitudeComputerUnit,
        bufferSummerUnit,
        bmsComputerUnit,
        lr2msUnit,
        bufferSmootherUnit,
        dbNormaliserUnit,
        nullUnit
    };

    void addUnit(DSPUnit unit, const std::string& source);

    Atomic<bool> initialised = false;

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
    void computeComplexMagnitude(const unsigned int srcFFTBufferIndex, const unsigned int destBufferIndex);

    void compute(const unsigned int xGroupsize = 1, const unsigned int yGroupsize = 1, const unsigned int zGroupsize = 1) const;

    ComputeShaderProgram* getUnit(DSPUnit shaderName);

    float dbFloor = 6.0f;
    float dbCeiling = -90.0f;
    float smoothingAlpha = 0.9;
    void updateSmoothingValues();

    unsigned int numWorkGroups = 1;
    unsigned int log2ofBufferSize = 0;
    unsigned int blockSize = 1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OpenGLAudioEngine);
};