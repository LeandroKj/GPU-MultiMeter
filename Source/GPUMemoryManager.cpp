#include "GPUMemoryManager.h"

void GPUMemoryManager::addSSBO(const unsigned int sizeInFourBytesBlocks, SSBOType type)
{
    
    if (SSBOs.find(type) != SSBOs.end())
    {
        initialized = false;
        return;
    }

    SSBOs[type] = std::make_unique<SSBO>(sizeInFourBytesBlocks, type);

}

bool GPUMemoryManager::bindSSBO(SSBOType type)
{
    if (SSBOs.find(type) == SSBOs.end() || SSBOs[type].get() == nullptr) { return false; }
    SSBOs[type]->bind();
    return true;
}

void GPUMemoryManager::reset()
{
    SSBOs.clear();

}

bool GPUMemoryManager::ok()
{
    return initialized;
}
