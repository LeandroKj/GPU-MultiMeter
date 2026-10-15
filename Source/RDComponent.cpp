#pragma once
#include "RDComponent.h"

#include "Utilities.h"
#include "GPUAudioProcessor.h"
#include "GPUMemory.h"
#include "MetersManager.h"
#include "Meter.h"

using namespace juce::gl;

RDComponent::RDComponent(SyncBuffer& buf)
    : OpenGLAudioManager(buf)
{
    static_assert(
            (GRID_WIDTH / GPU_WARP > 0)
        &&  (GRID_WIDTH % 32 == 0)
        );

    //setOpaque(true);

}

RDComponent::~RDComponent()
{
    release();
}

bool RDComponent::initialise()
{
    bool ok = true;

    //Grid
    gridDisplayer.reset(new OpenGLShaderProgram(getContext()));
    ok = ok && gridDisplayer->addVertexShader(ShaderPreprocessor::parseShader("Vertex.vert"));
    ok = ok && gridDisplayer->addFragmentShader(ShaderPreprocessor::parseShader("Grid.frag"));
    ok = ok && gridDisplayer->link();
    gridDisplayer->use();
    gridDisplayer->setUniform("tex", 0);

    //Audio stuff
    ok = ok && prepareToPlay(*OpenGLContext::getCurrentContext());

    return ok;
}

void RDComponent::render()
{
    gridDisplayer->use();

    drawNewFrame();

    drawFps();
}

void RDComponent::shutdown()
{
    //Grid============
    gridDisplayer.reset();
    release();
}

void RDComponent::process()
{
    if (shouldUpdateGrid.compareAndSetBool(false, true)) {
        rdSimulator.updateGrid();
    }

    //Bisognerebbe aggiungere dei controlli sugli input in modo che non vadano oltre le dimensioni degli ssbo
    dspManager.bmsComputer(0, 1, 2);
}

bool RDComponent::prepare()
{
    bool ok = true;

    //SSBO=====================================
    ok = ok && gpuMemory.addSSBO(3, SSBOFormat::gpubuffer | SSBOFormat::stereo, SSBOName::audio);
    ok = ok && gpuMemory.addSSBO(2, SSBOFormat::gpubuffer | SSBOFormat::stereo | SSBOFormat::complex | SSBOFormat::doubles, SSBOName::fftaux);
    ok = ok && gpuMemory.addSSBO(2 * GPU_BUFFER_SIZE_BYTES, SSBOName::twiddles);

    ok = ok && gpuMemory.fillSSBO(SSBOName::twiddles, 0, GPU_BUFFER_SIZE_BYTES, dspManager.generateTwiddleFactors().data());
    
    ok = ok && rdSimulator.initialize(GRID_WIDTH, GRID_HEIGHT);

    //GPUAudioProcessor========================
    ok = ok && dspManager.initialize();

    //Timer
    startTimerHz(FPS);

    return ok;
}

void RDComponent::release()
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
