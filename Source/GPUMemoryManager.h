#pragma once
#include <JuceHeader.h>

#include "SSBO.h"

class GPUMemoryManager
{
public:
    static unsigned int addSSBO(const unsigned int sizeInFourBytesBlocks, const bool isAudioSource = false);
    static bool bindAudioSource();
    static void reset();
private:

    static unsigned int bindingsCount;
    static int audioSourceBinding;
    static std::vector<std::unique_ptr<SSBO>> SSBOs;

    GPUMemoryManager() = delete;
};