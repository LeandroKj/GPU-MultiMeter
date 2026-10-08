#include "MetersManager.h"

#include "Utilities.h"

using namespace juce::gl;

void MeterManager::addMeter(const std::string fragmentFilepath
    , float normX, float normY
    , float width, float height,
    const std::string vertexFilepath)
{
    meters.emplace_back(std::make_unique<Meter>(*contextPtr, SHADER_PATH + vertexFilepath, SHADER_PATH + fragmentFilepath));
    int idx = meters.size() - 1;
    meters[idx]->setNormalizedPosition(normX, normY);
    meters[idx]->setSize(width, height);

}

void MeterManager::reset()
{
    while (meters.size() != 0)
    {
        meters[0].reset();
        meters.erase(meters.begin());
    }

}

void MeterManager::updateDPIScaleFactor()
{
    for (int i = 0; i < meters.size(); i++)
    {
        meters[i]->updateDPIScaleFactor();
    }

}

void MeterManager::draw()
{
    for (int i = 0; i < meters.size(); i++)
    {
        meters[i]->draw();
    }

}

void MeterManager::setContext(OpenGLContext* context)
{
    contextPtr = context;

}

OpenGLContext* MeterManager::contextPtr = nullptr;
std::vector<std::unique_ptr<Meter>> MeterManager::meters;


