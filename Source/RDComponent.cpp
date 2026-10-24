#pragma once
#include "RDComponent.h"

#include "Utilities.h"
#include "GPUAudioEngine.h"
#include "GPUMemory.h"
#include "MetersManager.h"
#include "Meter.h"

using namespace juce::gl;

RDComponent::RDComponent()
    : SharedContextOpenGLComponent("Grid.frag")
{
    static_assert(
            (GRID_WIDTH / GPU_WARP > 0)
        &&  (GRID_WIDTH % 32 == 0)
        );

}

void RDComponent::parentSizeChanged()
{
    setBoundsRelative(0.25f, 0.25f, 0.5f, 0.5f);
}

bool RDComponent::initialise(OpenGLShaderProgram& shader)
{
    bool ok = true;

    //Grid
    shader.setUniform("tex", 0);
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
