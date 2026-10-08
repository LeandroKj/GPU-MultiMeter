#pragma once
#include <JuceHeader.h>

#include "Meter.h"

class MeterManager
{
public:
    static void addMeter(const std::string fragmentFilepath 
        , float normX, float normY
        , float width, float height,
        const std::string vertexFilepath = "../../Source/shaders/Vertex.vert");
    static void updateDPIScaleFactor();
    static void reset();
    static void draw();
    static void setContext(OpenGLContext* context);

private:

    static OpenGLContext* contextPtr;
    static std::vector<std::unique_ptr<Meter>> meters;

    MeterManager() = delete;
};