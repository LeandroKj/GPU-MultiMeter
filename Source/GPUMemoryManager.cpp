#include "GPUMemoryManager.h"

unsigned int GPUMemoryManager::addSSBO(const unsigned int sizeInFourBytesBlocks, const bool isAudioSource)
{
    SSBOs.emplace_back(std::make_unique<SSBO>(sizeInFourBytesBlocks, bindingsCount));

    if (isAudioSource) { audioSourceBinding = bindingsCount; }

    return bindingsCount++;
}

void GPUMemoryManager::reset()
{
    while (SSBOs.size() != 0)
    {
        SSBOs[0].reset();
        SSBOs.erase(SSBOs.begin());
    }

    bindingsCount = 0;
}

bool GPUMemoryManager::bindAudioSource()
{
    if (audioSourceBinding < 0 || audioSourceBinding >= bindingsCount) { return false; }
    if (SSBOs[audioSourceBinding].get() == nullptr) { return false; }
    SSBOs[audioSourceBinding]->bind();
    return true;
}

unsigned int GPUMemoryManager::bindingsCount = 0;
int GPUMemoryManager::audioSourceBinding = -1;
std::vector<std::unique_ptr<SSBO>> GPUMemoryManager::SSBOs;