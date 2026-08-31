#include "DSPManager.h"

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



void DSPManager::highPassFilter(const unsigned int srcBufferIndex, const unsigned int destBufferIndex)
{
    shaders["highPassFilterUnit"]->setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
    shaders["highPassFilterUnit"]->setUniform1ui("u_DestBufferIndex", destBufferIndex);
    shaders["highPassFilterUnit"]->compute(GPU_BUFFER_SIZE, 1, 1);
}

void DSPManager::gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const float gain)
{
    shaders["gainApplierUnit"]->setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
    shaders["gainApplierUnit"]->setUniform1ui("u_DestBufferIndex", destBufferIndex);
    shaders["gainApplierUnit"]->setUniform1i("u_FeatureIndex", -1);
    shaders["gainApplierUnit"]->setUniform1f("u_Gain", gain);
    shaders["gainApplierUnit"]->compute(GPU_BUFFER_SIZE, 1, 1);
}

void DSPManager::gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int featureIndex)
{
    shaders["gainApplierUnit"]->setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
    shaders["gainApplierUnit"]->setUniform1ui("u_DestBufferIndex", destBufferIndex);
    shaders["gainApplierUnit"]->setUniform1i("u_FeatureIndex", int(featureIndex));
    shaders["gainApplierUnit"]->compute(GPU_BUFFER_SIZE, 1, 1);
}

void DSPManager::magnitudeComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int magnitudeIndex, const unsigned int inverseMagnitudeIndex)
{
    gainApplier(srcBufferIndex, auxBufferIndex, 1.0f);
    for (int numGroups = GPU_BUFFER_SIZE / (2); numGroups > 0; numGroups /= 2)
    {
        shaders["partialPeakFinderUnit"]->setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
        shaders["partialPeakFinderUnit"]->setUniform1ui("u_AuxBufferIndex", auxBufferIndex);
        shaders["partialPeakFinderUnit"]->setUniform1ui("u_MagnitudeIndex", magnitudeIndex);
        shaders["partialPeakFinderUnit"]->setUniform1ui("u_InverseMagnitudeIndex", inverseMagnitudeIndex);
        shaders["partialPeakFinderUnit"]->compute(numGroups, 1, 1);
    }

}

void DSPManager::rmsComputer(const unsigned int srcBufferIndex, const unsigned int rmsIndex, const float alpha)
{
    shaders["rmsComputerUnit"]->setUniform1ui("u_Quantums", 1 << 10);
    shaders["rmsComputerUnit"]->setUniform1f("u_Alpha", alpha);
    shaders["rmsComputerUnit"]->setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
    shaders["rmsComputerUnit"]->setUniform1ui("u_RMSIndex", rmsIndex);
    shaders["rmsComputerUnit"]->compute(1, 1, 1);
}

void DSPManager::fftComputer(const unsigned int srcBufferIndex, const unsigned int destBufferIndex)
{
    gainApplier(srcBufferIndex, destBufferIndex, 1.0f);
    generateTwiddleFactors();

    for (int i = 1; i < GPU_BUFFER_SIZE; i << 1)
    {
        shaders["butterfliesUnit"]->setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
        shaders["butterfliesUnit"]->setUniform1ui("u_DestBufferIndex", destBufferIndex);
        shaders["butterfliesUnit"]->setUniform1ui("u_Stride", i);
        shaders["butterfliesUnit"]->compute(GPU_BUFFER_SIZE / 32, 1 , 1);
    }
}

void DSPManager::generateTwiddleFactors()
{
    //Qui si generano i diversi twiddle factor in un dedicato ssbo di dimensione Nlog(N)/2.
}

void DSPManager::reset()
{
    shaders.clear();
}

std::unordered_map<std::string, std::unique_ptr<ComputeShaderProgram>> DSPManager::shaders;

bool DSPManager::initialized = true;