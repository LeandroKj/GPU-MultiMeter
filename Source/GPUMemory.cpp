#include "GPUMemory.h"

void GPUMemory::addSSBO(const unsigned int sizeInFourBytesBlocks, SSBOType type)
{
    
    if (SSBOs.find(type) != SSBOs.end())
    {
        initialized = false;
        return;
    }

    SSBOs[type] = std::make_unique<SSBO>(sizeInFourBytesBlocks, type);

}

bool GPUMemory::bindSSBO(SSBOType type)
{
    if (SSBOs.find(type) == SSBOs.end() || SSBOs[type].get() == nullptr) { return false; }
    SSBOs[type]->bind();
    return true;
}

void GPUMemory::releaseResources()
{
    SSBOs.clear();
}

bool GPUMemory::ok()
{
    return initialized;
}
