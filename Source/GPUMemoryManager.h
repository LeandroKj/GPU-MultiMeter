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
    static void addSSBO(const unsigned int sizeInFourBytesBlocks, SSBOType type);
    static bool bindSSBO(SSBOType type);
    static void reset();
    static bool ok();

private:

    static std::unordered_map<int, std::unique_ptr<SSBO>> SSBOs;
    static bool initialized;

    GPUMemoryManager() = delete;
};