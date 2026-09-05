#include "DSPManager.h"
#include "GPUMemoryManager.h"

//DSP units:
    // 1. Filtro high-pass (readonly uint u_SrcBufferIndex, uint u_DestBufferIndex)
    // 2. GainApplier (readonly uint u_SrcBufferIndex, uint u_DestBufferIndex, readonly float u_Gain)
    // 2. GainApplier (readonly uint u_SrcBufferIndex, uint u_DestBufferIndex, readonly uint u_FeatureIndex = -1)
    // 3. Magnitude computer (readonly uint u_SrcBufferIndex, readonly uint u_DestIndex)
    // 4. Rms computer (readonly uint u_SrcBufferIndex, readonly uint u_DestIndex)

bool DSPManager::initialize()
{
    addUnit("rmsComputerUnit", "../../Source/shaders/RmsComputer.comp");

    addUnit("partialPeakFinderUnit", "../../Source/shaders/PartialPeakFinder.comp");

    addUnit("gainApplierUnit", "../../Source/shaders/GainApplier.comp");

    addUnit("highPassFilterUnit", "../../Source/shaders/HighPassFilter.comp");

    addUnit("butterfliesUnit", "../../Source/shaders/ButterfliesComputer.comp");

    generateTwiddleFactors();

    return initialized;
}

void DSPManager::addUnit(std::string name, const std::string& filepath)
{
    if (shaders.find(name) != shaders.end())
    {
        initialized = false;
        return;
    }
    
    shaders[name]  = std::make_unique<ComputeShaderProgram>();
    initialized = initialized && (shaders[name])->createFromFilepath(filepath);
}



void DSPManager::highPassFilter(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int lastSampleIndex)
{
    bind("highPassFilterUnit");
    setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
    setUniform1ui("u_DestBufferIndex", destBufferIndex);
    setUniform1ui("u_LastSampleIndex", lastSampleIndex);
    compute(GPU_BUFFER_SIZE / 32, 1, 1);
}

void DSPManager::gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const float gain)
{
    bind("gainApplierUnit");
    setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
    setUniform1ui("u_DestBufferIndex", destBufferIndex);
    setUniform1i("u_FeatureIndex", -1);
    setUniform1f("u_Gain", gain);
    compute(GPU_BUFFER_SIZE / 32, 1, 1);
}

void DSPManager::gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int featureIndex)
{
    bind("gainApplierUnit");
    setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
    setUniform1ui("u_DestBufferIndex", destBufferIndex);
    setUniform1i("u_FeatureIndex", int(featureIndex));
    compute(GPU_BUFFER_SIZE / 32, 1, 1);
}

void DSPManager::magnitudeComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int magnitudeIndex, const unsigned int inverseMagnitudeIndex)
{
    gainApplier(srcBufferIndex, auxBufferIndex, 1.0f);

    bind("partialPeakFinderUnit");
    for (int numGroups = GPU_BUFFER_SIZE / (2); numGroups > 0; numGroups /= 2)
    {
        setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
        setUniform1ui("u_AuxBufferIndex", auxBufferIndex);
        setUniform1ui("u_MagnitudeIndex", magnitudeIndex);
        setUniform1ui("u_InverseMagnitudeIndex", inverseMagnitudeIndex);
        compute(numGroups, 1, 1);
    }

}

void DSPManager::rmsComputer(const unsigned int srcBufferIndex, const unsigned int rmsIndex, const float alpha)
{
    bind("rmsComputerUnit");
    setUniform1ui("u_Quantums", 1 << 10);
    setUniform1f("u_Alpha", alpha);
    setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
    setUniform1ui("u_RMSIndex", rmsIndex);
    compute(1, 1, 1); //Aggiusta sta implementazione sequenziale del cazzo
}

void DSPManager::fftComputer(const unsigned int srcBufferIndex, const unsigned int destBufferIndex)
{
    gainApplier(srcBufferIndex, destBufferIndex, 1.0f);

    bind("bitInversionUnit");
    setUniform1ui("u_Buffer", destBufferIndex);
    compute();

    bind("butterfliesUnit");
    for (int i = 1; i < GPU_BUFFER_SIZE; i << 1)
    {
        setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
        setUniform1ui("u_DestBufferIndex", destBufferIndex);
        setUniform1ui("u_Stride", i);
        compute(GPU_BUFFER_SIZE / 32, 1 , 1);
    }
}

void DSPManager::generateTwiddleFactors()
{
    float twiddles[GPU_BUFFER_SIZE / 2];
    float pi = 3.14159265358979323846f;
    float theta = (-2.0f * pi / GPU_BUFFER_SIZE);
    for (int k = 0; k < GPU_BUFFER_SIZE / 4; k++)
    {
        twiddles[2 * k] = sin(theta * k);
        twiddles[2 * k + 1] = cos(theta * k);
    }

    GPUMemoryManager::bindTwiddles();
    glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, GPU_BUFFER_SIZE_BYTES/2, (void*)(&twiddles));

}

void DSPManager::reset()
{
    shaders.clear();
}

std::unordered_map<std::string, std::unique_ptr<ComputeShaderProgram>> DSPManager::shaders;
ComputeShaderProgram* DSPManager::boundShader = nullptr;

bool DSPManager::initialized = true;

int DSPManager::getUniformLocation(const std::string& name)
{
    if (boundShader == nullptr) { return -1; }

    return boundShader->getUniformLocation(name);
}

void DSPManager::setUniform1f(const std::string& name, float f0)
{
    
    GLCall(glUniform1f(getUniformLocation(name), f0));
}

void DSPManager::setUniform1i(const std::string& name, int i0)
{
    
    GLCall(glUniform1i(getUniformLocation(name), i0));
}

void DSPManager::setUniform1ui(const std::string& name, unsigned int i0)
{
    
    GLCall(glUniform1ui(getUniformLocation(name), i0));
}

void DSPManager::setUniform2f(const std::string& name, float f0, float f1)
{
    
    GLCall(glUniform2f(getUniformLocation(name), f0, f1));
}

void DSPManager::setUniform2ui(const std::string& name, unsigned int i0, unsigned int i1)
{
    
    GLCall(glUniform2ui(getUniformLocation(name), i0, i1));
}

void DSPManager::setUniform3ui(const std::string& name, unsigned int i0, unsigned int i1, unsigned int i2)
{
    
    GLCall(glUniform3ui(getUniformLocation(name), i0, i1, i2));
}

void DSPManager::setUniform4f(const std::string& name, float f0, float f1, float f2, float f3)
{
    
    GLCall(glUniform4f(getUniformLocation(name), f0, f1, f2, f3));
}

void DSPManager::setUniform4ui(const std::string& name, unsigned int i0, unsigned int i1, unsigned int i2, unsigned int i3)
{
    
    GLCall(glUniform4ui(getUniformLocation(name), i0, i1, i2, i3));
}

void DSPManager::setUniformMat4f(const std::string& name, const glm::mat4& matrix)
{
    
    GLCall(glUniformMatrix4fv(getUniformLocation(name), 1, GL_FALSE, &matrix[0][0]));
}

void DSPManager::bind(const std::string& shaderName)
{
    jassert(shaders.find(shaderName) != shaders.end());

    shaders[shaderName]->bind();
    boundShader = shaders[shaderName].get();

}

void DSPManager::compute(unsigned int xGroupsize, unsigned int yGroupsize, unsigned int zGroupsize)
{
    if (boundShader == nullptr) { return; }
    
    GLCall(glDispatchCompute(xGroupsize, yGroupsize, zGroupsize));
    GLCall(glMemoryBarrier(GL_ALL_BARRIER_BITS));
}
