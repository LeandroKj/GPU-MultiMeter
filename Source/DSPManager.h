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

    static void reset();

private:
    static bool addUnit(std::shared_ptr<ComputeShaderProgram>& ptr, const std::string& filepath);

    static std::shared_ptr<ComputeShaderProgram> rmsComputerUnit;
    static std::shared_ptr<ComputeShaderProgram> partialPeakFinderUnit;
    static std::shared_ptr<ComputeShaderProgram> gainApplierUnit;
    static std::shared_ptr<ComputeShaderProgram> highPassFilterUnit;

    DSPManager() = delete;
};
