#pragma once
#include <JuceHeader.h>

#include "SSBO.h"

enum SSBOType
{
    audioSource,
    features,
    twiddles,
    fftaux
};

class GPUMemoryManager
{
public:

    GPUMemoryManager() = default;

    void addSSBO(const unsigned int sizeInFourBytesBlocks, SSBOType type);
    bool bindSSBO(SSBOType type);
    void reset();
    bool ok();

private:

    std::unordered_map<SSBOType, std::unique_ptr<SSBO>> SSBOs;
    bool initialized = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GPUMemoryManager);
};