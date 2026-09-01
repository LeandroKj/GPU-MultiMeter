#pragma once
#include <JuceHeader.h>

#include "SSBO.h"

class GPUMemoryManager
{
public:
    static unsigned int addSSBO(const unsigned int sizeInFourBytesBlocks, const bool isAudioSource = false, const bool isTwiddles = false);
    static bool bindAudioSource();
    static bool bindTwiddles();
    static void reset();

private:

    static bool checkBinding(unsigned int binding);
    
    static unsigned int bindingsCount;
    static int audioSourceBinding;
    static int twiddlesBinding;
    static std::vector<std::unique_ptr<SSBO>> SSBOs;

    GPUMemoryManager() = delete;
};