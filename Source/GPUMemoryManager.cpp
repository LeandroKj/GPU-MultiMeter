#include "GPUMemoryManager.h"

unsigned int GPUMemoryManager::addSSBO(const unsigned int sizeInFourBytesBlocks, const bool isAudioSource, const bool isTwiddles)
{
    SSBOs.emplace_back(std::make_unique<SSBO>(sizeInFourBytesBlocks, bindingsCount));

    if (isAudioSource) { audioSourceBinding = bindingsCount; }
    else if (isTwiddles) { twiddlesBinding = bindingsCount; }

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
    if (!checkBinding(audioSourceBinding)) { return false; }
    SSBOs[audioSourceBinding]->bind();
    return true;
}

bool GPUMemoryManager::bindTwiddles()
{
    if (!checkBinding(twiddlesBinding)) { return false; }
    SSBOs[twiddlesBinding]->bind();
    return true;
}

bool GPUMemoryManager::checkBinding(unsigned int binding)
{
    if (binding < 0 || binding >= bindingsCount) { return false; }
    if (SSBOs[binding].get() == nullptr) { return false; }
}

unsigned int GPUMemoryManager::bindingsCount = 0;
int GPUMemoryManager::audioSourceBinding = -1;
int GPUMemoryManager::twiddlesBinding = -1;
std::vector<std::unique_ptr<SSBO>> GPUMemoryManager::SSBOs;