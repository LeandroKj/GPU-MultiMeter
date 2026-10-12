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

    bool ok = true;

    //SSBO=====================================
    ok = ok && gpuMemory.addSSBO(3, SSBOFormat::gpubuffer | SSBOFormat::stereo, SSBOName::audio);
    ok = ok && gpuMemory.addSSBO(2, SSBOFormat::gpubuffer | SSBOFormat::stereo | SSBOFormat::complex | SSBOFormat::doubles, SSBOName::fftaux);
    ok = ok && gpuMemory.addSSBO(2 * GPU_BUFFER_SIZE_BYTES, SSBOName::twiddles);

    ok = ok && gpuMemory.fillSSBO(SSBOName::twiddles, 0, GPU_BUFFER_SIZE_BYTES, dspManager.generateTwiddleFactors().data());

    //Grid
    gridDisplayer.reset(new OpenGLShaderProgram(openGLContext));
    ok = ok && gridDisplayer->addVertexShader(ShaderPreprocessor::parseShader("Vertex.vert"));
    ok = ok && gridDisplayer->addFragmentShader(ShaderPreprocessor::parseShader("Grid.frag"));
    ok = ok && gridDisplayer->link();
    gridDisplayer->use();
    gridDisplayer->setUniform("tex", 0);
    
    ok = ok && rdSimulator.initialize(GRID_WIDTH, GRID_HEIGHT);

    //GPUAudioProcessor========================
    ok = ok && dspManager.initialize();

    //Devono stare dopo che initialised diventa true
    initialised.set(ok);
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

            if (!initialised.get()) { return; }

            if (copyAudioToGPUMemory(0)) {

                //Bisognerebbe aggiungere dei controlli sugli input in modo che non vadano oltre le dimensioni degli ssbo
                dspManager.bmsComputer(0, 1, 2);

            }

        }, false);
    }

}

bool RDComponent::copyAudioToGPUMemory(unsigned int bufferIndex)
{
    if (auto audioData = syncBuf.getNextBuffer())
    {
        unsigned int offset = 2 * GPU_BUFFER_SIZE_BYTES * bufferIndex;
        return      gpuMemory.fillSSBO(SSBOName::audio, offset, GPU_BUFFER_SIZE_BYTES, audioData[0])
                &&  gpuMemory.fillSSBO(SSBOName::audio, offset + GPU_BUFFER_SIZE_BYTES, GPU_BUFFER_SIZE_BYTES, audioData[1]);
    }

    return false;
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