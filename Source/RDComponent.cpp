#pragma once
#include "RDComponent.h"

#include "Utilities.h"
#include "GPUAudioProcessor.h"
#include "GPUMemory.h"
#include "MetersManager.h"
#include "Meter.h"

using namespace juce::gl;

RDComponent::RDComponent(SyncBuffer& buf)
    : rdSimulator(gpuMemory)
    , lock("render-dsp-lock")
    , syncBuf(buf)
{
    static_assert(  GPU_BUFFER_SIZE >= 128
                &&  (GPU_BUFFER_SIZE & (GPU_BUFFER_SIZE - 1)) == 0
                &&  (GRID_WIDTH / GPU_WARP > 0)
                &&  (GRID_WIDTH % 32 == 0)
                );

	setOpaque(false);

}

RDComponent::~RDComponent()
{
    shutdownOpenGL();

}

void RDComponent::initialise()
{
    InterProcessLock::ScopedLockType GLLock(lock);

    //currentContext->setContinuousRepainting(true);
    //currentContext->setSwapInterval(0);

    //MeterManager::setContext(&openGLContext);

    //glThread = std::make_unique<GLThread>(*currentContext);

    //Meter============================
    //MeterManager::addMeter(, "Waveform.frag"
    //                            , -0.9f, -0.9f
    //                            , 800, 300);
    //MeterManager::addMeter(, "Debug.frag"
    //                            , -1.0f, 0.0f
    //                            , 800, 300);
    /*MeterManager::addMeter("RMS.frag"
                                , 0.9f, -1.0f
                                , 30, 350);*/
    //MeterManager::addMeter("Grid.frag"
    //                            , -1.0f, -1.0f
    //                            , 800, 600);

    /*gridDisplayer = std::make_unique<Meter>(openGLContext
        , "Vertex.vert"
        , "Grid.frag");

    gridDisplayer->setNormalizedPosition(-0.9f, -0.9f);
    gridDisplayer->setSize(900, 700);
    gridDisplayer->updateDPIScaleFactor();

    OpenGLShaderProgram& TEMPORARYp = gridDisplayer->TEMPORARYgetProgram();
    TEMPORARYp.use();
    TEMPORARYp.setUniform("tex", 0);*/

    //SSBO=====================================
    gpuMemory.addSSBO(3, SSBOFormat::buffer | SSBOFormat::stereo, SSBOName::audio);
    gpuMemory.addSSBO(2, SSBOFormat::buffer | SSBOFormat::stereo | SSBOFormat::complex | SSBOFormat::doubles, SSBOName::fftaux);
    dspManager.generateTwiddleFactorsSSBO(gpuMemory);

    //Grid
    gridDisplayer.reset(new OpenGLShaderProgram(openGLContext));
    gridDisplayer->addVertexShader(ShaderPreprocessor::parseShader("Vertex.vert"));
    gridDisplayer->addFragmentShader(ShaderPreprocessor::parseShader("Grid.frag"));
    gridDisplayer->link();
    gridDisplayer->use();
    gridDisplayer->setUniform("tex", 0);


    //GPUAudioProcessor========================
    initialised.set(dspManager.initialize() && rdSimulator.initialize(GRID_WIDTH, GRID_HEIGHT) && gpuMemory.ok());

    //Devono stare dopo che initialised diventa true
    updateDPIScaleFactor();
    const MessageManagerLock lk;
    syncBuf.addChangeListener(this);
    startTimerHz(FPS);
}

void RDComponent::render()
{
    InterProcessLock::ScopedLockType lk(lock);

    using namespace juce::gl;
    if (!initialised.get())
    { 
        drawErrorPage(NormalizedCorners(-1.0f, 1.0f, 1.0f, -1.0f));
        return;
    }

    //DBG("Frame n " + frames);

    frames++;

    drawNewFrame();

    drawFps();

}

void RDComponent::shutdown()
{
    InterProcessLock::ScopedLockType GLLock(lock);

    //devono stare all'inizio
    initialised.set(false);
    
    {
        const MessageManagerLock lk;
        syncBuf.removeChangeListener(this);
        stopTimer();
    }

    //Grid============
    gridDisplayer.reset();

    //Computers========
    dspManager.releaseResources();
    rdSimulator.releaseResources();

    //Memory===========
    gpuMemory.releaseResources();
}

void RDComponent::updateDPIScaleFactor()
{
    if (!initialised.get()) { return; }

    MeterManager::updateDPIScaleFactor();
}

void RDComponent::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
    glClearColor(1.0f, 0.5f, 0.5f, 1.0f);
}

void RDComponent::timerCallback()
{
    if (&openGLContext == nullptr) { return; }

    shouldUpdateGrid.set(true);
    //openGLContext.triggerRepaint();
}

void RDComponent::changeListenerCallback(ChangeBroadcaster* source)
{
    if (auto buf = dynamic_cast<SyncBuffer*>(source))
    {

        openGLContext.executeOnGLThread([this, buf](OpenGLContext& ctx) {

            InterProcessLock::ScopedLockType GLLock(lock);

            if (&ctx == nullptr || !initialised.get()) { return; }

            if (dspManager.copyNewBufferToGPUMemory(*buf, gpuMemory, 0)) {

                //Bisognerebbe aggiungere dei controlli sugli input in modo che non vadano oltre le dimensioni degli ssbo
                dspManager.bmsComputer(0, 1, 2);

            }

        }, false);
    }

}

void RDComponent::drawFps()
{
    auto snap = Time::getMillisecondCounter();
    fps = 1000.0f / (float)(snap - lastSnap);
    lastSnap = snap;

    glBegin(GL_LINES);

    for (float y = 0.0f; y < 1.0f; y += 0.1f)
    {
        glVertex2f(0.90f, y);
        glVertex2f(0.95f, y);
    }

    glVertex2f(0.920f, (fps / 10000.0f));
    glVertex2f(0.920f, 0.0f);
    glVertex2f(0.925f, (fps / 1000.0f));
    glVertex2f(0.925f, 0.0f);
    glVertex2f(0.930f, (fps / 100.0f));
    glVertex2f(0.930f, 0.0f);

    glVertex2f(0.915f, 480.0f / (float)GPU_BUFFER_SIZE);
    glVertex2f(0.935f, 480.0f / (float)GPU_BUFFER_SIZE);

    glEnd();
}

void RDComponent::drawNewFrame()
{
    if (shouldUpdateGrid.compareAndSetBool(false, true)) {
        InterProcessLock::ScopedLockType lk(lock);
        rdSimulator.updateGrid();
    }

    clear();

    gridDisplayer->use();

    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(-1.0f, -1.0f);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(-1.0f, 1.0f);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(1.0f, 1.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(1.0f, -1.0f);
    glEnd();

}

void RDComponent::drawErrorPage(NormalizedCorners corners, Colour c)
{
    glBegin(GL_LINES);
    glColor3f(c.getFloatRed(), c.getFloatGreen(), c.getFloatBlue());
    glVertex2f(corners.L, corners.D);
    glVertex2f(corners.R, corners.U);
    glVertex2f(corners.L, corners.U);
    glVertex2f(corners.R, corners.D);
    glEnd(); 
}