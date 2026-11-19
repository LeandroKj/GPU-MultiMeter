#pragma once
#include "RDComponent.h"

#include "Utilities.h"

using namespace juce::gl;

RDComponent::RDComponent(AudioProcessorValueTreeState& apvts)
    : SharedContextOpenGLComponent("Grid.frag")
    , rdSimulator(apvts)
{
    static_assert(
            (GRID_WIDTH / GPU_WARP > 0)
        &&  (GRID_WIDTH % 32 == 0)
        );

}

bool RDComponent::initialise(OpenGLShaderProgram& shader)
{
    bool ok = true;

    //Grid
    shader.setUniform("gridData", 0);
    ok = ok && rdSimulator.initialize(GRID_WIDTH, GRID_HEIGHT);

    //Timer
    {
        const MessageManagerLock lk;
        startTimerHz(FPS);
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
