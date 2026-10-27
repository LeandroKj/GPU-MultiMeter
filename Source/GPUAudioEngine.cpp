#include "GPUAudioEngine.h"

OpenGLAudioProcessor::OpenGLAudioProcessor(SyncBuffer& buf)
    : syncBuf(buf)
{}

void OpenGLAudioProcessor::addUnit(DSPUnit name, const std::string& filepath)
{
    if (shaders.find(name) != shaders.end())
    {
        initialised.set(false);
        return;
    }

    //MIGLIORAMENTO: al posto di creare l'oggetto e controllare se va tutto bene separatamente,
    // crearlo direttamente con il filepath nel costruttore e nel caso non vada a buon fine lanciare
    // un'eccezione
    shaders[name] = std::make_unique<ComputeShaderProgram>();
    initialised.set(initialised.get() && (shaders[name])->createFromFilepath(filepath));
}

bool OpenGLAudioProcessor::prepareToPlay(OpenGLContext& ctx)
{
    if (ctx.isActive())
    {
        context = &ctx;

        initialised.set(true);

        addUnit(partialPeakFinderUnit, "PartialPeakFinder.comp");
        addUnit(gainApplierUnit, "GainApplier.comp");
        addUnit(highPassFilterUnit, "HighPassFilter.comp");
        addUnit(butterfliesUnit, "ButterfliesComputer.comp");
        addUnit(fftPreparationUnit, "FFTPreparation.comp");
        addUnit(bmsComputerUnit, "BMSComputer.comp");
        addUnit(complexMagnitudeComputerUnit, "ComplexMagnitudeComputer.comp");
        addUnit(bufferSummerUnit, "BufferSummerStep.comp");
        addUnit(lr2msUnit, "MidSide.comp");

    }

    return initialised.get();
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

void OpenGLAudioProcessor::computeComplexMagnitude(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, bool mono, bool normalizedToDB)
{
    bind(complexMagnitudeComputerUnit);
    setUniform("u_SrcBufferIndex", srcBufferIndex);
    setUniform("u_DestBufferIndex", destBufferIndex);
    setUniform("u_NormalizedToDB", (unsigned int)normalizedToDB);
    compute(GPU_NUM_WORKGROUPS, mono ? 1 : 2);
}

void OpenGLAudioProcessor::fftComputer(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, bool normalize)
{
    computeFFT(srcBufferIndex);

    computeComplexMagnitude(0, destBufferIndex, false, normalize);

}

void OpenGLAudioProcessor::bmsComputer(const unsigned int srcBufferIndex, const unsigned int separatedMagnitudesBufferIndex, const unsigned int mixedMagnitudesBufferIndex, const unsigned int corrAndSigmaBufferIndex)
{
    fftComputer(srcBufferIndex, separatedMagnitudesBufferIndex);

    bind(bmsComputerUnit);
    setUniform("u_CorrAndSigmaBufferIndex", corrAndSigmaBufferIndex);
    setUniform("u_MagnitudesBufferIndex", separatedMagnitudesBufferIndex);
    compute(GPU_NUM_WORKGROUPS);

    computeComplexMagnitude(1, mixedMagnitudesBufferIndex, true, true);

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

void OpenGLAudioProcessor::releaseResources()
{
    //Deve stare all'inizio
    initialised.set(false);

    shaders.clear();
}

//bool GPUAudioEngine::initialize()
//{
//    initialized.set(true);
//
//    addUnit(partialPeakFinderUnit,          "PartialPeakFinder.comp");
//    addUnit(gainApplierUnit,                "GainApplier.comp");
//    addUnit(highPassFilterUnit,             "HighPassFilter.comp");
//    addUnit(butterfliesUnit,                "ButterfliesComputer.comp");
//    addUnit(fftPreparationUnit,             "FFTPreparation.comp");
//    addUnit(bmsComputerUnit,                "BMSComputer.comp");
//    addUnit(complexMagnitudeComputerUnit,   "ComplexMagnitudeComputer.comp");
//    addUnit(bufferSummerUnit,               "BufferSummerStep.comp");
//
//    return initialized.get();
//}

//void GPUAudioEngine::addUnit(DSPUnit name, const std::string& filepath)
//{
//    if (shaders.find(name) != shaders.end())
//    {
//        initialized.set(false);
//        return;
//    }
//    
//    //MIGLIORAMENTO: al posto di creare l'oggetto e controllare se va tutto bene separatamente,
//    // crearlo direttamente con il filepath nel costruttore e nel caso non vada a buon fine lanciare
//    // un'eccezione
//    shaders[name]  = std::make_unique<ComputeShaderProgram>();
//    initialized.set(initialized.get() && (shaders[name])->createFromFilepath(filepath));
//}
//
//void ComputeShaderDSPFunctions::highPassFilter(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int lastSampleIndex)
//{
//    bind(highPassFilterUnit);
//    setUniform("u_SrcBufferIndex", srcBufferIndex);
//    setUniform("u_DestBufferIndex", destBufferIndex);
//    setUniform("u_LastSampleIndex", lastSampleIndex);
//    compute(GPU_NUM_WORKGROUPS, 2);
//}
//
//void ComputeShaderDSPFunctions::gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const float gain)
//{
//    bindGain(srcBufferIndex, destBufferIndex);
//    setUniform("u_Gain", gain);
//    setUniform("u_Type", GainApplierType::simpleFloat);
//    compute(GPU_NUM_WORKGROUPS);
//}
//
//void ComputeShaderDSPFunctions::gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int featureIndex)
//{
//    bindGain(srcBufferIndex, destBufferIndex);
//    setUniform("u_FeatureIndex", featureIndex);
//    setUniform("u_Type", GainApplierType::feature);
//    compute(GPU_NUM_WORKGROUPS);
//}
//
//void ComputeShaderDSPFunctions::buffersMultiplier(const unsigned int src1BufferIndex, const unsigned int src2BufferIndex, const unsigned int destBufferIndex, bool divide)
//{
//    bindGain(src1BufferIndex, destBufferIndex);
//    setUniform("u_Src2BufferIndex", src2BufferIndex);
//    setUniform("u_Type", divide ? GainApplierType::reciprocalPerSample : GainApplierType::perSample);
//    compute(GPU_NUM_WORKGROUPS);
//}
//
//void ComputeShaderDSPFunctions::magnitudeComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int magnitudeIndex, const unsigned int inverseMagnitudeIndex)
//{
//    gainApplier(srcBufferIndex, auxBufferIndex, 1.0f);
//
//    bind(partialPeakFinderUnit);
//    setUniform("u_SrcBufferIndex", srcBufferIndex);
//    setUniform("u_AuxBufferIndex", auxBufferIndex);
//    setUniform("u_MagnitudeIndex", magnitudeIndex);
//    setUniform("u_InverseMagnitudeIndex", inverseMagnitudeIndex);
//    for (int numGroups = GPU_BUFFER_SIZE / (2); numGroups > 0; numGroups /= 2)
//    {
//        compute(numGroups);
//    }
//
//}
//
//void ComputeShaderDSPFunctions::rmsComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int rmsIndex)
//{
//    bindGain(srcBufferIndex, auxBufferIndex);
//    setUniform("u_Type", GainApplierType::perSample | GainApplierType::simpleFloat);
//    setUniform("u_Src2BufferIndex", srcBufferIndex);
//    setUniform("u_Gain", 1.0f / GPU_BUFFER_SIZE);
//    compute(GPU_NUM_WORKGROUPS, 2);
//
//    bind(bufferSummerUnit);
//    setUniform("u_AuxBufferIndex", auxBufferIndex);
//    setUniform("u_RMSIndex", rmsIndex);
//    for (int numWG = GPU_NUM_WORKGROUPS / 2; numWG > 0; numWG = numWG >> 1)
//    {
//        compute(numWG, 2);
//    }
//
//}
//
//void ComputeShaderDSPFunctions::bindGain(const unsigned int srcBufferIndex, const unsigned int destBufferIndex)
//{
//    bind(gainApplierUnit);
//    setUniform("u_SrcBufferIndex", srcBufferIndex);
//    setUniform("u_DestBufferIndex", destBufferIndex);
//}
//
//void ComputeShaderDSPFunctions::computeFFT(const unsigned int srcBufferIndex)
//{
//    bind(fftPreparationUnit);
//    setUniform("u_SrcBufferIndex", srcBufferIndex);
//    compute(GPU_NUM_WORKGROUPS, 2);
//
//    bind(butterfliesUnit);
//    for (int i = 0; i < LOG2_GPU_BUFFER_SIZE; i++)
//    {
//        setUniform("u_Stride", 1u << i);
//        compute(GPU_NUM_WORKGROUPS / 2, 2);
//    }
//
//}
//
//void ComputeShaderDSPFunctions::computeComplexMagnitude(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, bool mono, bool normalizedToDB)
//{
//    bind(complexMagnitudeComputerUnit);
//    setUniform("u_SrcBufferIndex", srcBufferIndex);
//    setUniform("u_DestBufferIndex", destBufferIndex);
//    setUniform("u_NormalizedToDB", (unsigned int)normalizedToDB);
//    compute(GPU_NUM_WORKGROUPS, mono ? 1 : 2);
//}
//
//void ComputeShaderDSPFunctions::fftComputer(const unsigned int srcBufferIndex, const unsigned int destBufferIndex)
//{
//    computeFFT(srcBufferIndex);
//
//    computeComplexMagnitude(0, destBufferIndex);
//
//}
//
//void ComputeShaderDSPFunctions::bmsComputer(const unsigned int srcBufferIndex, const unsigned int magBufferIndex, const unsigned int corrAndSigmaBufferIndex)
//{
//    fftComputer(srcBufferIndex, magBufferIndex);
//
//    bind(bmsComputerUnit);
//    setUniform("u_CorrAndSigmaBufferIndex", corrAndSigmaBufferIndex);
//    setUniform("u_MagnitudesBufferIndex", magBufferIndex);
//    compute(GPU_NUM_WORKGROUPS);
//
//    computeComplexMagnitude(1, magBufferIndex, true, true);
//
//}
//
//ComputeShaderDSPFunctions::ComputeShaderDSPFunctions(GPUAudioEngine& eng)
//    : engine(eng)
//{}
//
//std::vector<double> ComputeShaderDSPFunctions::generateTwiddleFactors()
//{
//    std::vector<double> twiddles(GPU_BUFFER_SIZE);
//    double theta = (-2.0f * PI / GPU_BUFFER_SIZE);
//    for (int k = 0; k < GPU_BUFFER_SIZE / 2; k++)
//    {
//        twiddles[2 * k] = cos(theta * k);
//        twiddles[2 * k + 1] = sin(theta * k);
//    }
//
//    return twiddles;
//}
//
//void GPUAudioEngine::releaseResources()
//{
//    shaders.clear();
//}
//
//void ComputeShaderDSPFunctions::setUniform(const std::string& name, float f0)
//{
//    if (auto shader = getUnit(engine.boundShader))
//    {
//        shader->setUniform1f(name, f0);
//    }
//}
//
//void ComputeShaderDSPFunctions::setUniform(const std::string& name, unsigned int i0)
//{
//    if (auto shader = getUnit(engine.boundShader))
//    {
//        shader->setUniform1ui(name, i0);
//    }
//    
//}
//
//void ComputeShaderDSPFunctions::bind(DSPUnit shaderName)
//{
//    if (auto shader = getUnit(shaderName))
//    { 
//        shader->bind();
//        engine.boundShader = shaderName;
//    }
//
//}
//
//void ComputeShaderDSPFunctions::compute(const unsigned int xGroupsize, const unsigned int yGroupsize, const unsigned int zGroupsize) const
//{
//    if (!engine.initialized.get()) { return; }
//    ComputeShaderProgram::dispatchComputation(xGroupsize, yGroupsize, zGroupsize);
//}
//
//ComputeShaderProgram* ComputeShaderDSPFunctions::getUnit(DSPUnit shaderName)
//{
//    //Sarebbe fighissimo trasformare questa funzione in una sorta di executeOnUnitIfFound(DSPUnit shaderName, lambda{})
//    // che esegue l'azione se la trova, altrimenti jassert(engine.initialized.get())
//    if (!engine.initialized.get()) { return  nullptr; }
//
//    if (auto shader = engine.shaders.find(shaderName);
//        shader != engine.shaders.end())
//    {
//        return shader->second.get();
//    }
//    else
//    {
//        jassert(engine.initialized.get());
//    }
//
//    return nullptr;
//}
