#include "MetersManager.h"

using namespace juce::gl;

void MeterManager::addMeter(const std::string& vertexFilepath, const std::string& fragmentFilepath
    , float normX, float normY
    , float width, float height)
{
    meters.emplace_back(std::make_unique<Meter>(*contextPtr, vertexFilepath, fragmentFilepath));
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

    glBegin(GL_LINES);
    glColor3f(0.0f, 0.0f, 1.0f);
    glVertex2f(0.0f, 0.95f);
    glVertex2f(((wFrameCount - rFrameCount)% 150) / 150.0f, 0.95f);
    glEnd();

}

void MeterManager::setContext(OpenGLContext* context)
{
    contextPtr = context;

}

OpenGLContext* MeterManager::contextPtr = nullptr;
std::vector<std::unique_ptr<Meter>> MeterManager::meters;
unsigned int MeterManager::wFrameCount = 0;
unsigned int MeterManager::rFrameCount = 0;


