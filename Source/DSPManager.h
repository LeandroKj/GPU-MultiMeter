#pragma once
#include <JuceHeader.h>

#include "Renderer.h"
#include "ComputeShaderProgram.h"

#include "glm/glm.hpp"

enum DSPUnit
{
    rmsComputerUnit,
    partialPeakFinderUnit,
    gainApplierUnit,
    highPassFilterUnit,
    butterfliesUnit,
    fftPreparationUnit,
    fftMagnitudeComputerUnit

};

class DSPManager
{

public:
    static bool initialize();

    static void highPassFilter(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int lastSampleIndex);
    static void gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const float gain);
    static void gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int featureIndex);
    static void magnitudeComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int magnitudeIndex, const unsigned int reverseMagnitudeIndex);
    static void rmsComputer(const unsigned int srcBufferIndex, const unsigned int rmsIndex, const float alpha);
    static void fftComputer(const unsigned int srcBufferIndex, const unsigned int destBufferIndex);

    static void reset();

private:
    static void addUnit(DSPUnit name, const std::string& filepath);
    static void bind(DSPUnit shaderName);
    static void compute(unsigned int xGroupsize, unsigned int yGroupsize, unsigned int zGroupsize);

    static void generateTwiddleFactors();
    struct CDouble {
        double real;
        double imag;
    };

    static bool initialized;

    static std::unordered_map<DSPUnit, std::unique_ptr<ComputeShaderProgram>> shaders;
    static ComputeShaderProgram* boundShader;

    //Set uniforms
    static void setUniform1f(const std::string& name, float f0);
    static void setUniform1i(const std::string& name, int i0);
    static void setUniform1ui(const std::string& name, unsigned int i0);
    static void setUniform2f(const std::string& name, float f0, float f1);
    static void setUniform2ui(const std::string& name, unsigned int i0, unsigned int i1);
    static void setUniform3ui(const std::string& name, unsigned int i0, unsigned int i1, unsigned int i2);
    static void setUniform4ui(const std::string& name, unsigned int i0, unsigned int i1, unsigned int i2, unsigned int i3);
    static void setUniform4f(const std::string& name, float f0, float f1, float f2, float f3);
    static void setUniformMat4f(const std::string& name, const glm::mat4& matrix);

    static int getUniformLocation(const std::string& name);


    DSPManager() = delete;
};
