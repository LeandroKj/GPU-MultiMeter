#include "RDComponent.h"

#include "PluginParameters.h"

using namespace juce::gl;

RDComponent::RDComponent(AudioProcessorValueTreeState& apvts)
    : SharedContextOpenGLComponent("Grid.frag")
    , rdSimulator(apvts)
{}

bool RDComponent::initialise(OpenGLShaderProgram& shader)
{
    bool ok = true;

    //Grid
    shader.setUniform("gridData", 0);
    ok = ok && rdSimulator.initialize(Parameters::GRID_WIDTH, Parameters::GRID_HEIGHT);

    //Timer
    {
        const MessageManagerLock lk;
        startTimerHz(Parameters::FPS);
    }

    return ok;
}

void RDComponent::render()
{
    if (shouldUpdateGrid.compareAndSetBool(false, true)) {
        rdSimulator.updateGrid();
    }

    drawNewFrame();
}

void RDComponent::shutdown()
{
    {
        const MessageManagerLock lk;
        stopTimer();
    }

    rdSimulator.releaseResources();
}

void RDComponent::timerCallback()
{
    shouldUpdateGrid.set(true);
}
