#pragma once
#include <JuceHeader.h>

#include "Renderer.h"
#include "Shaders.h"

class DSPManager
{

public:
    static bool initialize();

    static void highPassFilter(const unsigned int srcBufferIndex, const unsigned int destBufferIndex);
    static void gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const float gain);
    static void gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int featureIndex);
    static void magnitudeComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int magnitudeIndex, const unsigned int reverseMagnitudeIndex);
    static void rmsComputer(const unsigned int srcBufferIndex, const unsigned int rmsIndex, const float alpha);
    static void fftComputer(const unsigned int srcBufferIndex, const unsigned int destBufferIndex);

    static void reset();

private:
    static void addUnit(std::string name, const std::string& filepath);

    static void generateTwiddleFactors();

    static bool initialized;

    static std::unordered_map<std::string, std::unique_ptr<ComputeShaderProgram>> shaders;

    DSPManager() = delete;
};
