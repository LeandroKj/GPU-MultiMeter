#include "GPUAudioEngine.h"

#include "ShaderPreprocessor.h"
#include "ComputeShadersSource.h"

bool OpenGLAudioEngine::prepareToPlay(unsigned int log2ofblocksize
                                    , unsigned int numberOfStereoBuffers
                                    , unsigned int numberOfFeatures
                                    , unsigned int auxiliaryBufferIndex)
{
    if (!OpenGLContext::getCurrentContext())
    {
        return false;
    }

    log2ofBufferSize = log2ofblocksize;
    blockSize = 1 << log2ofBufferSize;
    numWorkGroups = blockSize / ShaderPreprocessor::GPU_WARP;

    if (numberOfStereoBuffers == 0) { jassertfalse; return false; }
    maxAudioIndex = numberOfStereoBuffers - 1;
    auxBufferIndex = auxiliaryBufferIndex;

    maxFeatureIndex = numberOfFeatures - 1;

    shaders.clear();
    try
    {
        SharedResourcePointer<ShaderPreprocessor> preprocessor;
        addUnit(gainApplierUnit,                preprocessor->parseShader(ComputeSource::GainApplier                  ));
        addUnit(highPassFilterUnit,             preprocessor->parseShader(ComputeSource::HighPassFilter               ));
        addUnit(butterfliesUnit,                preprocessor->parseShader(ComputeSource::ButterfliesComputer          ));
        addUnit(fftPreparationUnit,             preprocessor->parseShader(ComputeSource::FFTPreparation               ));
        addUnit(bmsComputerUnit,                preprocessor->parseShader(ComputeSource::BMSComputer                  ));
        addUnit(complexMagnitudeComputerUnit,   preprocessor->parseShader(ComputeSource::ComplexMagnitudeComputer     ));
        addUnit(bufferSummerUnit,               preprocessor->parseShader(ComputeSource::BufferSummerStep             ));
        addUnit(lr2msUnit,                      preprocessor->parseShader(ComputeSource::MidSide                      ));
        addUnit(bufferSmootherUnit,             preprocessor->parseShader(ComputeSource::BufferSmoother               ));
        addUnit(dbNormaliserUnit,               preprocessor->parseShader(ComputeSource::DBNormaliser                 ));
    }
    catch (...)
    {
        return false;
    }

    initialised.set(true);

    return true;

}

void OpenGLAudioEngine::addUnit(DSPUnit unit, const std::string& source)
{
    jassert(!getUnit(unit));
    shaders[unit] = std::make_unique<ComputeShaderProgram>(ShaderPreprocessor::getInstance()->parseShader(source));
    
}

void OpenGLAudioEngine::highPassFilter(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int lastSampleIndex)
{
    jassert(srcBufferIndex != destBufferIndex);

    bind(highPassFilterUnit);
    setAudioIndex("u_SrcBufferIndex", srcBufferIndex);
    setAudioIndex("u_DestBufferIndex", destBufferIndex);
    setAudioIndex("u_LastSampleIndex", lastSampleIndex);
    compute(numWorkGroups, 2);
}

void OpenGLAudioEngine::gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const float gain)
{
    bindGain(srcBufferIndex, destBufferIndex);
    setUniform("u_Gain", gain);
    setUniform("u_Type", GainApplierType::simpleFloat);
    compute(numWorkGroups, 2);
}

void OpenGLAudioEngine::gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int featureIndex)
{
    bindGain(srcBufferIndex, destBufferIndex);
    setFeatureIndex("u_FeatureIndex", featureIndex);
    setUniform("u_Type", GainApplierType::feature);
    compute(numWorkGroups, 2);
}

void OpenGLAudioEngine::lr2ms(const unsigned int srcBufferIndex, const unsigned int destBufferIndex)
{
    jassert(srcBufferIndex != destBufferIndex);

    bind(lr2msUnit);
    setAudioIndex("u_SrcBufferIndex", srcBufferIndex);
    setAudioIndex("u_DestBufferIndex", destBufferIndex);
    compute(numWorkGroups, 2);

}

void OpenGLAudioEngine::buffersMultiplier(const unsigned int src1BufferIndex, const unsigned int src2BufferIndex, const unsigned int destBufferIndex, bool divide)
{
    bindGain(src1BufferIndex, destBufferIndex);
    setAudioIndex("u_Src2BufferIndex", src2BufferIndex);
    setUniform("u_Type", divide ? GainApplierType::reciprocalPerSample : GainApplierType::perSample);
    compute(numWorkGroups, 2);
}

void OpenGLAudioEngine::toNormalizedDB(const unsigned int srcBufferIndex, const unsigned int destBufferIndex)
{
    bind(dbNormaliserUnit);
    setAudioIndex("u_SrcBufferIndex", srcBufferIndex);
    setAudioIndex("u_DestBufferIndex", destBufferIndex);
    compute(numWorkGroups, 2);
}

void OpenGLAudioEngine::prepareRMS(const unsigned int srcBufferIndex)
{
    bind(gainApplierUnit);
    setAudioIndex("u_SrcBufferIndex", srcBufferIndex);
    setUniform("u_DestBufferIndex", auxBufferIndex);
    setUniform("u_Type", GainApplierType::perSample | GainApplierType::simpleFloat);
    setAudioIndex("u_Src2BufferIndex", srcBufferIndex);
    setUniform("u_Gain", 1.0f / blockSize);
    compute(numWorkGroups, 2);
}

void OpenGLAudioEngine::prepareRMSSum(bool shouldSmooth, bool isCalculatingBrightness, const unsigned int destFeatureIndex)
{
    bind(bufferSummerUnit);
    setUniform("u_ShouldSmooth", (unsigned int)shouldSmooth);
    setUniform("u_CalculatingBrightness", (unsigned int)isCalculatingBrightness);
    setUniform("u_AuxBufferIndex", auxBufferIndex);
    setFeatureIndex("u_ValueIndex", destFeatureIndex);

}

void OpenGLAudioEngine::runRMSSum()
{
    for (int numWG = numWorkGroups / 2; numWG > 0; numWG = numWG >> 1)
    {
        compute(numWG, 2);
    }
}

void OpenGLAudioEngine::brightnessComputer(const unsigned int nonSmoothedPreHpRMSIndex, const unsigned int postHpBufferIndex, const unsigned int brightnessIndex)
{
    prepareRMS(postHpBufferIndex);

    prepareRMSSum(false, true, brightnessIndex);
    setFeatureIndex("u_CoBEDenominatorIndex", nonSmoothedPreHpRMSIndex);

    runRMSSum();
}

void OpenGLAudioEngine::rmsComputer(const unsigned int srcBufferIndex, const unsigned int rmsIndex, const int smoothedRmsIndex)
{
    prepareRMS(srcBufferIndex);

    prepareRMSSum((unsigned int)(smoothedRmsIndex >= 0), false, rmsIndex);
    
    if (smoothedRmsIndex >= 0)
    {
        setFeatureIndex("u_SmoothedRMSIndex", smoothedRmsIndex);
    }

    runRMSSum();

}

void OpenGLAudioEngine::bindGain(const unsigned int srcBufferIndex, const unsigned int destBufferIndex)
{
    bind(gainApplierUnit);
    setAudioIndex("u_SrcBufferIndex", srcBufferIndex);
    setAudioIndex("u_DestBufferIndex", destBufferIndex);
}

void OpenGLAudioEngine::computeFFT(const unsigned int srcBufferIndex)
{
    bind(fftPreparationUnit);
    setAudioIndex("u_SrcBufferIndex", srcBufferIndex);
    compute(numWorkGroups, 2);

    bind(butterfliesUnit);
    for (int i = 0; i < log2ofBufferSize; i++)
    {
        setUniform("u_Stride", 1u << i);
        compute(numWorkGroups / 2, 2);
    }

}

void OpenGLAudioEngine::computeComplexMagnitude(const unsigned int srcFFTBufferIndex, const unsigned int destBufferIndex)
{
    bind(complexMagnitudeComputerUnit);
    setUniform("u_SrcFFTBufferIndex", srcFFTBufferIndex);
    setAudioIndex("u_DestBufferIndex", destBufferIndex);
    compute(numWorkGroups, 2);
}

void OpenGLAudioEngine::fftComputer(const unsigned int srcBufferIndex, const unsigned int destBufferIndex)
{
    computeFFT(srcBufferIndex);

    computeComplexMagnitude(0, destBufferIndex);

}

void OpenGLAudioEngine::bmsComputer(const unsigned int srcBufferIndex, const unsigned int separatedMagnitudesBufferIndex, const unsigned int mixedMagnitudesBufferIndex, const unsigned int corrAndSigmaBufferIndex)
{
    fftComputer(srcBufferIndex, separatedMagnitudesBufferIndex);

    bind(bmsComputerUnit);
    setAudioIndex("u_CorrAndSigmaBufferIndex", corrAndSigmaBufferIndex);
    setAudioIndex("u_MagnitudesBufferIndex", separatedMagnitudesBufferIndex);
    compute(numWorkGroups);

    computeComplexMagnitude(1, mixedMagnitudesBufferIndex);

}

void OpenGLAudioEngine::bufferSmoother(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, bool isAlreadyDB)
{
    bind(bufferSmootherUnit);
    setAudioIndex("u_SrcBufferIndex", srcBufferIndex);
    setAudioIndex("u_DestBufferIndex", destBufferIndex);
    setUniform("u_Linear", (unsigned int)isAlreadyDB);
    compute(numWorkGroups, 2);
}

void OpenGLAudioEngine::setUniform(const std::string& name, float f0)
{
    if (auto shader = getUnit(boundShader))
    {
        shader->setUniform1f(name, f0);
    }
}

void OpenGLAudioEngine::setUniform(const std::string& name, unsigned int i0)
{
    if (auto shader = getUnit(boundShader))
    {
        shader->setUniform1ui(name, i0);
    }

}

void OpenGLAudioEngine::setAudioIndex(const std::string& name, unsigned int idx)
{
    if (idx > maxAudioIndex) { jassertfalse; return; }
    setUniform(name, idx);
}

void OpenGLAudioEngine::setFeatureIndex(const std::string & name, unsigned int idx)
{
    if (idx > maxFeatureIndex) { jassertfalse; return; }
    setUniform(name, idx);
}

void OpenGLAudioEngine::bind(DSPUnit shaderName)
{
    if (shaderName == boundShader) { return; }

    if (auto shader = getUnit(shaderName))
    {
        shader->bind();
        boundShader = shaderName;
    }

}

void OpenGLAudioEngine::compute(const unsigned int xGroupsize, const unsigned int yGroupsize, const unsigned int zGroupsize) const
{
    if (!initialised.get()) { return; }
    ComputeShaderProgram::dispatchComputation(xGroupsize, yGroupsize, zGroupsize);
}

ComputeShaderProgram* OpenGLAudioEngine::getUnit(DSPUnit shaderName)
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

void OpenGLAudioEngine::updateSmoothingValues()
{
    bind(dbNormaliserUnit);
    setUniform("u_DBFloor", dbFloor);
    setUniform("u_DBCeil", dbCeiling);

    bind(bufferSummerUnit);
    setUniform("u_Delta", 20.0f * log10(smoothingAlpha) / (dbCeiling - dbFloor));
    setUniform("u_DBFloor", dbFloor);
    setUniform("u_DBCeil", dbCeiling);

    bind(bufferSmootherUnit);
    setUniform("u_Alpha", smoothingAlpha);
    setUniform("u_Delta", 20.0f * log10(smoothingAlpha) / (dbCeiling - dbFloor));
}

void OpenGLAudioEngine::releaseResources()
{
    //Deve stare all'inizio
    initialised.set(false);

    shaders.clear();
}

void OpenGLAudioEngine::setSmoothingAlpha(float alpha)
{
    smoothingAlpha = alpha;
    updateSmoothingValues();
}

void OpenGLAudioEngine::setDBRange(float floor, float ceiling)
{
    jassert(ceiling > floor);
    dbCeiling = ceiling;
    dbFloor = floor;
    updateSmoothingValues();

}
