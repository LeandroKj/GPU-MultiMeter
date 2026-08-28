#include "DSPManager.h"

//DSP units:
    // 1. Filtro high-pass (readonly uint u_SrcBufferIndex, uint u_DestBufferIndex)
    // 2. GainApplier (readonly uint u_SrcBufferIndex, uint u_DestBufferIndex, readonly float u_Gain)
    // 2. GainApplier (readonly uint u_SrcBufferIndex, uint u_DestBufferIndex, readonly uint u_FeatureIndex = -1)
    // 3. Magnitude computer (readonly uint u_SrcBufferIndex, readonly uint u_DestIndex)
    // 4. Rms computer (readonly uint u_SrcBufferIndex, readonly uint u_DestIndex)

bool DSPManager::initialize()
{
    bool ok = true;

    ok = ok && addUnit(rmsComputerUnit, "../../Source/shaders/RmsComputer.comp");

    ok = ok && addUnit(partialPeakFinderUnit, "../../Source/shaders/PartialPeakFinder.comp");

    ok = ok && addUnit(gainApplierUnit, "../../Source/shaders/GainApplier.comp");

    ok = ok && addUnit(highPassFilterUnit, "../../Source/shaders/HighPassFilter.comp");

    return ok;
}

bool DSPManager::addUnit(std::shared_ptr<ComputeShaderProgram>& ptr, const std::string& filepath)
{
    ptr = std::make_unique<ComputeShaderProgram>();
    return ptr->createFromFilepath(filepath);
}


void DSPManager::highPassFilter(const unsigned int srcBufferIndex, const unsigned int destBufferIndex)
{
    highPassFilterUnit->setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
    highPassFilterUnit->setUniform1ui("u_DestBufferIndex", destBufferIndex);
    highPassFilterUnit->compute(GPU_BUFFER_SIZE, 1, 1);
}

void DSPManager::gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const float gain)
{
    gainApplierUnit->setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
    gainApplierUnit->setUniform1ui("u_DestBufferIndex", destBufferIndex);
    gainApplierUnit->setUniform1i("u_FeatureIndex", -1);
    gainApplierUnit->setUniform1f("u_Gain", gain);
    gainApplierUnit->compute(GPU_BUFFER_SIZE, 1, 1);
}

void DSPManager::gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int featureIndex)
{
    gainApplierUnit->setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
    gainApplierUnit->setUniform1ui("u_DestBufferIndex", destBufferIndex);
    gainApplierUnit->setUniform1i("u_FeatureIndex", int(featureIndex));
    gainApplierUnit->compute(GPU_BUFFER_SIZE, 1, 1);
}

void DSPManager::magnitudeComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int magnitudeIndex, const unsigned int inverseMagnitudeIndex)
{
    for (int numGroups = GPU_BUFFER_SIZE / (2); numGroups > 0; numGroups /= 2)
    {
        //Al posto di sta storia dell'u_Init servirebbe una dsp unit apposta per copiare un buffer in un altro

        partialPeakFinderUnit->setUniform1f("u_Init", float(numGroups == (GPU_BUFFER_SIZE / 2)));
        partialPeakFinderUnit->setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
        partialPeakFinderUnit->setUniform1ui("u_AuxBufferIndex", auxBufferIndex);
        partialPeakFinderUnit->setUniform1ui("u_MagnitudeIndex", magnitudeIndex);
        partialPeakFinderUnit->setUniform1ui("u_InverseMagnitudeIndex", inverseMagnitudeIndex);
        partialPeakFinderUnit->compute(numGroups, 1, 1);
    }

}

void DSPManager::rmsComputer(const unsigned int srcBufferIndex, const unsigned int rmsIndex, const float alpha)
{
    rmsComputerUnit->setUniform1ui("u_Quantums", 1 << 10);
    rmsComputerUnit->setUniform1f("u_Alpha", alpha);
    rmsComputerUnit->setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
    rmsComputerUnit->setUniform1ui("u_RMSIndex", rmsIndex);
    rmsComputerUnit->compute(1, 1, 1);
}

void DSPManager::reset()
{
    rmsComputerUnit.reset();
    partialPeakFinderUnit.reset();
    gainApplierUnit.reset();
    highPassFilterUnit.reset();

}

std::shared_ptr<ComputeShaderProgram> DSPManager::rmsComputerUnit;
std::shared_ptr<ComputeShaderProgram> DSPManager::partialPeakFinderUnit;
std::shared_ptr<ComputeShaderProgram> DSPManager::gainApplierUnit;
std::shared_ptr<ComputeShaderProgram> DSPManager::highPassFilterUnit;