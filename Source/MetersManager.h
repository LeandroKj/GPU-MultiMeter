#pragma once
#include <JuceHeader.h>

#include "Meter.h"

class MeterManager
{
public:
    static void addMeter(const std::string& vertexFilepath, const std::string& fragmentFilepath
        , float normX, float normY
        , float width, float height);
    static void updateDPIScaleFactor();
    static void reset();
    static void draw();
    static void setContext(OpenGLContext* context);

    static unsigned int wFrameCount;
    static unsigned int rFrameCount;

private:

    static OpenGLContext* contextPtr;
    static std::vector<std::unique_ptr<Meter>> meters;

    MeterManager() = delete;
};