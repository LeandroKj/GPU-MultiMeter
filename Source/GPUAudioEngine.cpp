#include "GPUAudioEngine.h"

#include "ShaderPreprocessor.h"
#include "ComputeShadersSource.h"

bool OpenGLAudioProcessor::prepareToPlay()
{
    if (!OpenGLContext::getCurrentContext())
    {
        return false;
    }

    shaders.clear();
    try
    {
        addUnit(partialPeakFinderUnit,          ComputeSource::PartialPeakFinder            );
        addUnit(gainApplierUnit,                ComputeSource::GainApplier                  );
        addUnit(highPassFilterUnit,             ComputeSource::HighPassFilter               );
        addUnit(butterfliesUnit,                ComputeSource::ButterfliesComputer          );
        addUnit(fftPreparationUnit,             ComputeSource::FFTPreparation               );
        addUnit(bmsComputerUnit,                ComputeSource::BMSComputer                  );
        addUnit(complexMagnitudeComputerUnit,   ComputeSource::ComplexMagnitudeComputer     );
        addUnit(bufferSummerUnit,               ComputeSource::BufferSummerStep             );
        addUnit(lr2msUnit,                      ComputeSource::MidSide                      );
        addUnit(bufferSmootherUnit,             ComputeSource::BufferSmoother               );
        addUnit(dbNormaliserUnit,               ComputeSource::DBNormaliser                 );
    }
    catch (...)
    {
        return false;
    }

    initialised.set(true);

    return true;

}

void OpenGLAudioProcessor::addUnit(DSPUnit unit, const std::string& source)
{
    jassert(!getUnit(unit));
    shaders[unit] = std::make_unique<ComputeShaderProgram>(ShaderPreprocessor::parseShader(source));
    
}

std::vector<double> OpenGLAudioProcessor::generateTwiddleFactors()
{
    std::vector<double> twiddles(GPU_BUFFER_SIZE);
    double theta = (-2.0 * PI / GPU_BUFFER_SIZE);
    for (int k = 0; k < GPU_BUFFER_SIZE / 2; k++)
    {
        twiddles[2 * k] = cos(theta * k);
        twiddles[2 * k + 1] = sin(theta * k);
    }

    return twiddles;
}

void OpenGLAudioProcessor::highPassFilter(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int lastSampleIndex)
{
    jassert(srcBufferIndex != destBufferIndex);

    bind(highPassFilterUnit);
    setUniform("u_SrcBufferIndex", srcBufferIndex);
    setUniform("u_DestBufferIndex", destBufferIndex);
    setUniform("u_LastSampleIndex", lastSampleIndex);
    compute(GPU_NUM_WORKGROUPS, 2);
}

void OpenGLAudioProcessor::gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const float gain)
{
    bindGain(srcBufferIndex, destBufferIndex);
    setUniform("u_Gain", gain);
    setUniform("u_Type", GainApplierType::simpleFloat);
    compute(GPU_NUM_WORKGROUPS, 2);
}

void OpenGLAudioProcessor::gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int featureIndex)
{
    bindGain(srcBufferIndex, destBufferIndex);
    setUniform("u_FeatureIndex", featureIndex);
    setUniform("u_Type", GainApplierType::feature);
    compute(GPU_NUM_WORKGROUPS, 2);
}

void OpenGLAudioProcessor::lr2ms(const unsigned int srcBufferIndex, const unsigned int destBufferIndex)
{
    jassert(srcBufferIndex != destBufferIndex);

    bind(lr2msUnit);
    setUniform("u_SrcBufferIndex", srcBufferIndex);
    setUniform("u_DestBufferIndex", destBufferIndex);
    compute(GPU_NUM_WORKGROUPS, 2);

}

void OpenGLAudioProcessor::buffersMultiplier(const unsigned int src1BufferIndex, const unsigned int src2BufferIndex, const unsigned int destBufferIndex, bool divide)
{
    bindGain(src1BufferIndex, destBufferIndex);
    setUniform("u_Src2BufferIndex", src2BufferIndex);
    setUniform("u_Type", divide ? GainApplierType::reciprocalPerSample : GainApplierType::perSample);
    compute(GPU_NUM_WORKGROUPS, 2);
}

void OpenGLAudioProcessor::toNormalizedDB(const unsigned int srcBufferIndex, const unsigned int destBufferIndex)
{
    bind(dbNormaliserUnit);
    setUniform("u_SrcBufferIndex", srcBufferIndex);
    setUniform("u_DestBufferIndex", destBufferIndex);
    compute(GPU_NUM_WORKGROUPS, 2);
}

void OpenGLAudioProcessor::magnitudeComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int magnitudeIndex, const unsigned int inverseMagnitudeIndex)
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

void OpenGLAudioProcessor::rmsComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int rmsIndex)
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

void OpenGLAudioProcessor::bindGain(const unsigned int srcBufferIndex, const unsigned int destBufferIndex)
{
    bind(gainApplierUnit);
    setUniform("u_SrcBufferIndex", srcBufferIndex);
    setUniform("u_DestBufferIndex", destBufferIndex);
}

void OpenGLAudioProcessor::computeFFT(const unsigned int srcBufferIndex)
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

void OpenGLAudioProcessor::computeComplexMagnitude(const unsigned int srcFFTBufferIndex, const unsigned int destBufferIndex)
{
    bind(complexMagnitudeComputerUnit);
    setUniform("u_SrcFFTBufferIndex", srcFFTBufferIndex);
    setUniform("u_DestBufferIndex", destBufferIndex);
    compute(GPU_NUM_WORKGROUPS, 2);
}

void OpenGLAudioProcessor::fftComputer(const unsigned int srcBufferIndex, const unsigned int destBufferIndex)
{
    computeFFT(srcBufferIndex);

    computeComplexMagnitude(0, destBufferIndex);

}

void OpenGLAudioProcessor::bmsComputer(const unsigned int srcBufferIndex, const unsigned int separatedMagnitudesBufferIndex, const unsigned int mixedMagnitudesBufferIndex, const unsigned int corrAndSigmaBufferIndex)
{
    fftComputer(srcBufferIndex, separatedMagnitudesBufferIndex);

    bind(bmsComputerUnit);
    setUniform("u_CorrAndSigmaBufferIndex", corrAndSigmaBufferIndex);
    setUniform("u_MagnitudesBufferIndex", separatedMagnitudesBufferIndex);
    compute(GPU_NUM_WORKGROUPS);

    computeComplexMagnitude(1, mixedMagnitudesBufferIndex);

}

void OpenGLAudioProcessor::bufferSmoother(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, bool isAlreadyDB)
{
    bind(bufferSmootherUnit);
    setUniform("u_SrcBufferIndex", srcBufferIndex);
    setUniform("u_DestBufferIndex", destBufferIndex);
    setUniform("u_Linear", (unsigned int)isAlreadyDB);
    compute(GPU_NUM_WORKGROUPS, 2);
}

void OpenGLAudioProcessor::setUniform(const std::string& name, float f0)
{
    if (auto shader = getUnit(boundShader))
    {
        shader->setUniform1f(name, f0);
    }
}

void OpenGLAudioProcessor::setUniform(const std::string& name, unsigned int i0)
{
    if (auto shader = getUnit(boundShader))
    {
        shader->setUniform1ui(name, i0);
    }

}

void OpenGLAudioProcessor::bind(DSPUnit shaderName)
{
    if (shaderName == boundShader) { return; }

    if (auto shader = getUnit(shaderName))
    {
        shader->bind();
        boundShader = shaderName;
    }

}

void OpenGLAudioProcessor::compute(const unsigned int xGroupsize, const unsigned int yGroupsize, const unsigned int zGroupsize) const
{
    if (!initialised.get()) { return; }
    ComputeShaderProgram::dispatchComputation(xGroupsize, yGroupsize, zGroupsize);
}

ComputeShaderProgram* OpenGLAudioProcessor::getUnit(DSPUnit shaderName)
{
    //Sarebbe fighissimo trasformare questa funzione in una sorta di executeOnUnitIfFound(DSPUnit shaderName, lambda{})
    // che esegue l'azione se la trova, altrimenti jassert(engine.initialized.get())
    if (!initialised.get()) { return  nullptr; }

    if (auto shader = shaders.find(shaderName);
        shader != shaders.end())
    {
        return shader->second.get();
    }
    else
    {
        jassert(initialised.get());
    }

    return nullptr;
}

void OpenGLAudioProcessor::updateSmoothingValues()
{
    bind(dbNormaliserUnit);
    setUniform("u_DBFloor", dbFloor);
    setUniform("u_DBCeil", dbCeiling);

    bind(bufferSummerUnit);
    setUniform("u_Alpha", smoothingAlpha);

    bind(bufferSmootherUnit);
    setUniform("u_Alpha", smoothingAlpha);
    setUniform("u_Delta", 20.0f * log10(smoothingAlpha) / (dbCeiling - dbFloor));
}

void OpenGLAudioProcessor::releaseResources()
{
    //Deve stare all'inizio
    initialised.set(false);

    shaders.clear();
}

void OpenGLAudioProcessor::setSmoothingAlpha(float alpha)
{
    smoothingAlpha = alpha;
    updateSmoothingValues();
}

void OpenGLAudioProcessor::setDBRange(float floor, float ceiling)
{
    jassert(ceiling > floor);
    dbCeiling = ceiling;
    dbFloor = floor;
    updateSmoothingValues();

}
