#pragma once
#include <JuceHeader.h>

struct NormalizedCorners
{
    float L = 0.0f;
    float R = 0.0f;
    float U = 0.0f;
    float D = 0.0f;
};

class Meter
{

public:
    Meter(const OpenGLContext& context, const std::string& vertexFilepath, const std::string& fragmentFilepath);
    ~Meter();

    virtual void draw();
    void setSize(float w, float h);
    void setNormalizedPosition(float x, float y);
    void updateDPIScaleFactor();

private:

    void updateNormalizationMatrix();
    inline void drawQuad(const NormalizedCorners corn);

    float size[2] = { 0.0f, 0.0f };
    float DPIScaleFactor = 1.0f;
    NormalizedCorners corners;
    dsp::Matrix<float> normMatrix = dsp::Matrix<float>(3,3);

    OpenGLShaderProgram screenShaderProgram;
    Component* parentComponent = nullptr;

};