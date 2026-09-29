#pragma once
#include <JuceHeader.h>

#include "SSBO.h"

enum SSBOType
{
    audio,
    features,
    twiddles,
    fftaux,
    grid
};

class GPUMemory
{
public:

    GPUMemory() = default;

    void addSSBO(const unsigned int sizeInFourBytesBlocks, SSBOType type);
    bool bindSSBO(SSBOType type);
    void releaseResources();
    bool ok();

private:

    std::unordered_map<SSBOType, std::unique_ptr<SSBO>> SSBOs;
    bool initialized = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GPUMemory);
};