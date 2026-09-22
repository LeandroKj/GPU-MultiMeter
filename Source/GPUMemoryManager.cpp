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
    while (SSBOs.size() != 0)
    {
        SSBOs[0].reset();
        SSBOs.erase(SSBOs.begin());
    }

}

bool GPUMemoryManager::ok()
{
    return initialized;
}

std::unordered_map<int, std::unique_ptr<SSBO>> GPUMemoryManager::SSBOs;
bool GPUMemoryManager::initialized = true;
