#include "GPUAudioProcessor.h"
#include "GPUMemory.h"

GPUAudioProcessor::GPUAudioProcessor(SyncBuffer& buf)
    : syncBuffer(buf)
{}

bool GPUAudioProcessor::initialize()
{
    addUnit(rmsComputerUnit, "../../Source/shaders/RmsComputer.comp");
    addUnit(partialPeakFinderUnit, "../../Source/shaders/PartialPeakFinder.comp");
    addUnit(gainApplierUnit, "../../Source/shaders/GainApplier.comp");
    addUnit(highPassFilterUnit, "../../Source/shaders/HighPassFilter.comp");
    addUnit(butterfliesUnit, "../../Source/shaders/ButterfliesComputer.comp");
    addUnit(fftPreparationUnit, "../../Source/shaders/FFTPreparation.comp");
    addUnit(fftMagnitudeComputerUnit, "../../Source/shaders/FFTMagnitudeComputer.comp");
    addUnit(interleaverUnit, "../../Source/shaders/InterleavingStage.comp");

    //SSBO================================
    memoryManager.addSSBO(GPU_BUFFER_SIZE * 10, SSBOType::audio);
    memoryManager.addSSBO(16, SSBOType::features);
    memoryManager.addSSBO(GPU_BUFFER_SIZE * 2, SSBOType::twiddles);
    memoryManager.addSSBO(4 * GPU_BUFFER_SIZE, SSBOType::fftaux);

    generateTwiddleFactors();

    return initialized && memoryManager.ok();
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
    setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
    setUniform1ui("u_DestBufferIndex", destBufferIndex);
    setUniform1ui("u_LastSampleIndex", lastSampleIndex);
    compute(GPU_NUM_WORKGROUPS, 1, 1);
}

void GPUAudioProcessor::gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const float gain)
{
    bind(gainApplierUnit);
    setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
    setUniform1ui("u_DestBufferIndex", destBufferIndex);
    setUniform1f("u_Gain", gain);
    setUniform1ui("u_Type", GainApplierType::simpleFloat);
    compute(GPU_NUM_WORKGROUPS, 1, 1);
}

void GPUAudioProcessor::gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int featureIndex)
{
    bind(gainApplierUnit);
    setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
    setUniform1ui("u_DestBufferIndex", destBufferIndex);
    setUniform1ui("u_FeatureIndex", featureIndex);
    setUniform1ui("u_Type", GainApplierType::feature);
    compute(GPU_NUM_WORKGROUPS, 1, 1);
}

void GPUAudioProcessor::buffersMultiplier(const unsigned int src1BufferIndex, const unsigned int src2BufferIndex, const unsigned int destBufferIndex)
{
    bind(gainApplierUnit);
    setUniform1ui("u_SrcBufferIndex", src1BufferIndex);
    setUniform1ui("u_Src2BufferIndex", src2BufferIndex);
    setUniform1ui("u_DestBufferIndex", destBufferIndex);
    setUniform1ui("u_Type", GainApplierType::perSample);
    compute(GPU_NUM_WORKGROUPS, 1, 1);
}

void GPUAudioProcessor::magnitudeComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int magnitudeIndex, const unsigned int inverseMagnitudeIndex)
{
    gainApplier(srcBufferIndex, auxBufferIndex, 1.0f);

    bind(partialPeakFinderUnit);
    for (int numGroups = GPU_BUFFER_SIZE / (2); numGroups > 0; numGroups /= 2)
    {
        setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
        setUniform1ui("u_AuxBufferIndex", auxBufferIndex);
        setUniform1ui("u_MagnitudeIndex", magnitudeIndex);
        setUniform1ui("u_InverseMagnitudeIndex", inverseMagnitudeIndex);
        compute(numGroups, 1, 1);
    }

}

void GPUAudioProcessor::rmsComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int rmsIndex, const float alpha)
{
    bind(gainApplierUnit);
    setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
    setUniform1ui("u_Src2BufferIndex", srcBufferIndex);
    setUniform1ui("u_DestBufferIndex", auxBufferIndex);
    setUniform1ui("u_Type", GainApplierType::perSample | GainApplierType::simpleFloat);
    setUniform1f("u_Gain", 1.0f / GPU_BUFFER_SIZE);
    compute(GPU_NUM_WORKGROUPS, 1, 1);

    return;
    bind(rmsComputerUnit);
    setUniform1ui("u_Quantums", 1 << 10);
    setUniform1f("u_Alpha", alpha);
    setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
    setUniform1ui("u_RMSIndex", rmsIndex);
    compute(1, 1, 1); //Aggiusta sta implementazione sequenziale del cazzo
}

void GPUAudioProcessor::fftComputer(const unsigned int srcBufferIndex, const unsigned int destBufferIndex)
{
    bind(fftPreparationUnit);
    setUniform1ui("u_SrcBufferIndex",   srcBufferIndex);
    compute(GPU_NUM_WORKGROUPS, 1, 1);

    bind(butterfliesUnit);
    for (int i = 0; i < LOG2_GPU_BUFFER_SIZE; i++)
    {
        setUniform1ui("u_Stride", 1 << i);
        compute(GPU_NUM_WORKGROUPS / 2, 1 , 1);
    }

    bind(fftMagnitudeComputerUnit);
    setUniform1ui("u_DestBufferIndex",   destBufferIndex);
    compute(GPU_NUM_WORKGROUPS, 1, 1);

}

void GPUAudioProcessor::generateTwiddleFactors()
{
    using namespace juce::gl;

    CDouble twiddles[GPU_BUFFER_SIZE / 2];
    double pi = 3.141592653589793115997963468544185161590576171875;
    double theta = (-2.0f * pi / GPU_BUFFER_SIZE);
    for (int k = 0; k < GPU_BUFFER_SIZE / 2; k++)
    {
        twiddles[k] = { cos(theta * k), sin(theta * k) };
    }

    if (memoryManager.bindSSBO(SSBOType::twiddles))
    {
        glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, GPU_BUFFER_SIZE_BYTES * 2, (void*)(&twiddles));
    }

}

void GPUAudioProcessor::reset()
{
    shaders.clear();
    memoryManager.reset();
}

bool GPUAudioProcessor::copyNewBufferToGPUMemory(unsigned int bufferIndex)
{
    SyncInfo info = syncBuffer.getNextBuffer();

    if (!info.chPtr[0] || !info.chPtr[1]) return false;

    memoryManager.bindSSBO(SSBOType::audio);
    unsigned int offset = 2 * GPU_BUFFER_SIZE_BYTES * bufferIndex;
    gl::glBufferSubData(gl::GL_SHADER_STORAGE_BUFFER, offset, GPU_BUFFER_SIZE_BYTES, info.chPtr[0]);
    gl::glBufferSubData(gl::GL_SHADER_STORAGE_BUFFER, offset + GPU_BUFFER_SIZE_BYTES, GPU_BUFFER_SIZE_BYTES, info.chPtr[1]);

    interleaveStereoChannels(bufferIndex);

    return true;
}

int GPUAudioProcessor::getUniformLocation(const std::string& name)
{
    if (boundShader == nullptr) { return -1; }

    return boundShader->getUniformLocation(name);
}

void GPUAudioProcessor::setUniform1f(const std::string& name, float f0)
{
    gl::glUniform1f(getUniformLocation(name), f0);
}

void GPUAudioProcessor::setUniform1i(const std::string& name, int i0)
{
    
    gl::glUniform1i(getUniformLocation(name), i0);
}

void GPUAudioProcessor::setUniform1ui(const std::string& name, unsigned int i0)
{
    
    gl::glUniform1ui(getUniformLocation(name), i0);
}

//void GPUAudioProcessor::setUniform2f(const std::string& name, float f0, float f1)
//{
//    
//    glUniform2f(getUniformLocation(name), f0, f1);
//}
//
//void GPUAudioProcessor::setUniform2ui(const std::string& name, unsigned int i0, unsigned int i1)
//{
//    
//    glUniform2ui(getUniformLocation(name), i0, i1);
//}
//
//void GPUAudioProcessor::setUniform3ui(const std::string& name, unsigned int i0, unsigned int i1, unsigned int i2)
//{
//    
//    glUniform3ui(getUniformLocation(name), i0, i1, i2);
//}
//
//void GPUAudioProcessor::setUniform4f(const std::string& name, float f0, float f1, float f2, float f3)
//{
//    
//    glUniform4f(getUniformLocation(name), f0, f1, f2, f3);
//}
//
//void GPUAudioProcessor::setUniform4ui(const std::string& name, unsigned int i0, unsigned int i1, unsigned int i2, unsigned int i3)
//{
//    
//    glUniform4ui(getUniformLocation(name), i0, i1, i2, i3);
//}
//
//void GPUAudioProcessor::setUniformMat4f(const std::string& name, const glm::mat4& matrix)
//{
//    
//    glUniformMatrix4fv(getUniformLocation(name), 1, GL_FALSE, &matrix[0][0]);
//}

void GPUAudioProcessor::bind(DSPUnit shaderName)
{
    jassert(shaders.find(shaderName) != shaders.end());

    shaders[shaderName]->bind();
    boundShader = shaders[shaderName].get();

}

void GPUAudioProcessor::compute(unsigned int xGroupsize, unsigned int yGroupsize, unsigned int zGroupsize)
{
    if (boundShader == nullptr) { return; }
    
    gl::glDispatchCompute(xGroupsize, yGroupsize, zGroupsize);
    gl::glMemoryBarrier(gl::GL_ALL_BARRIER_BITS);
}

void GPUAudioProcessor::interleaveStereoChannels(unsigned int bufferIndex)
{
    bind(interleaverUnit);
    for (int i = 0; i <= LOG2_GPU_BUFFER_SIZE; i++)
    {
        setUniform1ui("u_Stride", 1 << i);
        setUniform1ui("u_SrcBufferIndex", bufferIndex);
        compute(GPU_NUM_WORKGROUPS / 2, 1, 1);
    }

}
