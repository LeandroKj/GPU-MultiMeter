#include "GPUAudioProcessor.h"
#include "GPUMemory.h"

bool GPUAudioProcessor::initialize()
{
    addUnit(partialPeakFinderUnit,          "PartialPeakFinder.comp");
    addUnit(gainApplierUnit,                "GainApplier.comp");
    addUnit(highPassFilterUnit,             "HighPassFilter.comp");
    addUnit(butterfliesUnit,                "ButterfliesComputer.comp");
    addUnit(fftPreparationUnit,             "FFTPreparation.comp");
    addUnit(bmsComputerUnit,                "BMSComputer.comp");
    addUnit(complexMagnitudeComputerUnit,   "ComplexMagnitudeComputer.comp");
    addUnit(bufferSummerUnit,               "BufferSummerStep.comp");

    return initialized;
}

void GPUAudioProcessor::addUnit(DSPUnit name, const std::string& filepath)
{
    if (shaders.find(name) != shaders.end())
    {
        initialized = false;
        return;
    }
    
    shaders[name]  = std::make_unique<ComputeShaderProgram>();
    initialized = initialized && (shaders[name])->createFromFilepath(filepath);
}



void GPUAudioProcessor::highPassFilter(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int lastSampleIndex)
{
    bind(highPassFilterUnit);
    setUniform("u_SrcBufferIndex", srcBufferIndex);
    setUniform("u_DestBufferIndex", destBufferIndex);
    setUniform("u_LastSampleIndex", lastSampleIndex);
    compute(GPU_NUM_WORKGROUPS, 2);
}

void GPUAudioProcessor::gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const float gain)
{
    bindGain(srcBufferIndex, destBufferIndex);
    setUniform("u_Gain", gain);
    setUniform("u_Type", GainApplierType::simpleFloat);
    compute(GPU_NUM_WORKGROUPS);
}

void GPUAudioProcessor::gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int featureIndex)
{
    bindGain(srcBufferIndex, destBufferIndex);
    setUniform("u_FeatureIndex", featureIndex);
    setUniform("u_Type", GainApplierType::feature);
    compute(GPU_NUM_WORKGROUPS);
}

void GPUAudioProcessor::buffersMultiplier(const unsigned int src1BufferIndex, const unsigned int src2BufferIndex, const unsigned int destBufferIndex, bool divide)
{
    bindGain(src1BufferIndex, destBufferIndex);
    setUniform("u_Src2BufferIndex", src2BufferIndex);
    setUniform("u_Type", divide ? GainApplierType::reciprocalPerSample : GainApplierType::perSample);
    compute(GPU_NUM_WORKGROUPS);
}

void GPUAudioProcessor::magnitudeComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int magnitudeIndex, const unsigned int inverseMagnitudeIndex)
{
    gainApplier(srcBufferIndex, auxBufferIndex, 1.0f);

    bind(partialPeakFinderUnit);
    setUniform("u_SrcBufferIndex", srcBufferIndex);
    setUniform("u_AuxBufferIndex", auxBufferIndex);
    setUniform("u_MagnitudeIndex", magnitudeIndex);
    setUniform("u_InverseMagnitudeIndex", inverseMagnitudeIndex);
    for (int numGroups = GPU_BUFFER_SIZE / (2); numGroups > 0; numGroups /= 2)
    {
        compute(numGroups);
    }

}

void GPUAudioProcessor::rmsComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int rmsIndex)
{
    bindGain(srcBufferIndex, auxBufferIndex);
    setUniform("u_Type", GainApplierType::perSample | GainApplierType::simpleFloat);
    setUniform("u_Src2BufferIndex", srcBufferIndex);
    setUniform("u_Gain", 1.0f / GPU_BUFFER_SIZE);
    compute(GPU_NUM_WORKGROUPS, 2);

    bind(bufferSummerUnit);
    setUniform("u_AuxBufferIndex", auxBufferIndex);
    setUniform("u_RMSIndex", rmsIndex);
    for (int numWG = GPU_NUM_WORKGROUPS / 2; numWG > 0; numWG = numWG >> 1)
    {
        compute(numWG, 2);
    }

}

void GPUAudioProcessor::bindGain(const unsigned int srcBufferIndex, const unsigned int destBufferIndex)
{
    bind(gainApplierUnit);
    setUniform("u_SrcBufferIndex", srcBufferIndex);
    setUniform("u_DestBufferIndex", destBufferIndex);
}

void GPUAudioProcessor::computeFFT(const unsigned int srcBufferIndex)
{
    bind(fftPreparationUnit);
    setUniform("u_SrcBufferIndex", srcBufferIndex);
    compute(GPU_NUM_WORKGROUPS, 2);

    bind(butterfliesUnit);
    for (int i = 0; i < LOG2_GPU_BUFFER_SIZE; i++)
    {
        setUniform("u_Stride", 1u << i);
        compute(GPU_NUM_WORKGROUPS / 2, 2);
    }

}

void GPUAudioProcessor::computeComplexMagnitude(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, bool mono, bool normalizedToDB)
{
    bind(complexMagnitudeComputerUnit);
    setUniform("u_SrcBufferIndex", srcBufferIndex);
    setUniform("u_DestBufferIndex", destBufferIndex);
    setUniform("u_NormalizedToDB", (unsigned int)normalizedToDB);
    compute(GPU_NUM_WORKGROUPS, mono ? 1 : 2);
}

void GPUAudioProcessor::fftComputer(const unsigned int srcBufferIndex, const unsigned int destBufferIndex)
{
    computeFFT(srcBufferIndex);

    computeComplexMagnitude(0, destBufferIndex);

}

void GPUAudioProcessor::bmsComputer(const unsigned int srcBufferIndex, const unsigned int magBufferIndex, const unsigned int corrAndSigmaBufferIndex)
{
    fftComputer(srcBufferIndex, magBufferIndex);

    bind(bmsComputerUnit);
    setUniform("u_CorrAndSigmaBufferIndex", corrAndSigmaBufferIndex);
    setUniform("u_MagnitudesBufferIndex", magBufferIndex);
    compute(GPU_NUM_WORKGROUPS);

    computeComplexMagnitude(1, magBufferIndex, true, true);

}

std::vector<double> GPUAudioProcessor::generateTwiddleFactors()
{
    std::vector<double> twiddles(GPU_BUFFER_SIZE);
    double theta = (-2.0f * PI / GPU_BUFFER_SIZE);
    for (int k = 0; k < GPU_BUFFER_SIZE / 2; k++)
    {
        twiddles[2 * k] = cos(theta * k);
        twiddles[2 * k + 1] = sin(theta * k);
    }

    return twiddles;
}

void GPUAudioProcessor::releaseResources()
{
    shaders.clear();
}

void GPUAudioProcessor::setUniform(const std::string& name, float f0)
{
    if (boundShader == nullptr) { return; }
    boundShader->setUniform1f(name, f0);
}

void GPUAudioProcessor::setUniform(const std::string& name, unsigned int i0)
{
    if (boundShader == nullptr) { return; }
    boundShader->setUniform1ui(name, i0);
}

void GPUAudioProcessor::bind(DSPUnit shaderName)
{
    if (shaders.find(shaderName) == shaders.end()) { jassert(initialized); return; };

    boundShader = shaders[shaderName].get();

    if (boundShader == nullptr) { jassert(initialized); return; };

    boundShader->bind();
}

void GPUAudioProcessor::compute(const unsigned int xGroupsize, const unsigned int yGroupsize, const unsigned int zGroupsize)
{
    if (boundShader == nullptr) { return; }
    
    boundShader->dispatchComputation(xGroupsize, yGroupsize, zGroupsize);
}
