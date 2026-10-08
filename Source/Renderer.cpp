#pragma once
#include "Renderer.h"

#include "Utilities.h"
#include "GPUAudioProcessor.h"
#include "GPUMemory.h"
#include "MetersManager.h"
#include "Meter.h"

using namespace juce::gl;

MultiMeterRenderer::MultiMeterRenderer(SyncBuffer& buf)
    : dspManager(buf, gpuMemory)
    , rdSimulator(gpuMemory)
    , lock("render-dsp-lock")
    , syncBuf(buf)
{
    static_assert(  GPU_BUFFER_SIZE >= 128
                &&  (GPU_BUFFER_SIZE & (GPU_BUFFER_SIZE - 1)) == 0
                &&  (GRID_WIDTH / GPU_WARP > 0)
                &&  (GRID_WIDTH % 32 == 0)
                );


}

MultiMeterRenderer::~MultiMeterRenderer()
{
    if(auto c = OpenGLContext::getCurrentContext()) 
        c->detach();

}

void MultiMeterRenderer::newOpenGLContextCreated()
{
    currentContext = OpenGLContext::getCurrentContext();

    if (currentContext == nullptr) return;


    //currentContext->setContinuousRepainting(true);
    //currentContext->setSwapInterval(0);
    MeterManager::setContext(currentContext);

    //glThread = std::make_unique<GLThread>(*currentContext);

    //Meter============================
    //MeterManager::addMeter("../../Source/shaders/Vertex.vert"
    //                            , "../../Source/shaders/Waveform.frag"
    //                            , -0.9f, -0.9f
    //                            , 800, 300);
    //MeterManager::addMeter("../../Source/shaders/Vertex.vert"
    //                            , "../../Source/shaders/Debug.frag"
    //                            , -1.0f, 0.0f
    //                            , 800, 300);
    MeterManager::addMeter("../../Source/shaders/Vertex.vert"
                                , "../../Source/shaders/RMS.frag"
                                , 0.9f, -1.0f
                                , 30, 350);
    //MeterManager::addMeter("../../Source/shaders/Vertex.vert"
    //                            , "../../Source/shaders/Grid.frag"
    //                            , -1.0f, -1.0f
    //                            , 800, 600);

    gridDisplayer = std::make_unique<Meter>(*currentContext
        , "../../Source/shaders/Vertex.vert"
        , "../../Source/shaders/Grid.frag");

    gridDisplayer->setNormalizedPosition(-0.9f, -0.9f);
    gridDisplayer->setSize(900, 700);
    gridDisplayer->updateDPIScaleFactor();

    OpenGLShaderProgram& TEMPORARYp = gridDisplayer->TEMPORARYgetProgram();
    TEMPORARYp.use();
    TEMPORARYp.setUniform("tex", 0);

    //GPUAudioProcessor========================
    initialised.set(dspManager.initialize() && rdSimulator.initialize(GRID_WIDTH, GRID_HEIGHT));

    //Devono stare dopo che initialised diventa true
    updateDPIScaleFactor();
    const MessageManagerLock lk;
    syncBuf.addChangeListener(this);
    startTimerHz(FPS);
}

void MultiMeterRenderer::renderOpenGL()
{
    if (currentContext == nullptr) return;

    using namespace juce::gl;
    if (!initialised.get())
    { 
        drawErrorPage(NormalizedCorners(-1.0f, 1.0f, 1.0f, -1.0f));
        return;
    }

    //DBG("Frame n " + frames);

    frames++;

    drawNewFrame();

    gridDisplayer->draw();

    drawFps();

}

void MultiMeterRenderer::openGLContextClosing()
{
    //devono stare all'inizio
    initialised.set(false);
    const MessageManagerLock lk;
    syncBuf.removeChangeListener(this);
    stopTimer();

    //Meter============
    MeterManager::reset();

    //Computers========
    dspManager.releaseResources();
    rdSimulator.releaseResources();

    //Memory===========
    gpuMemory.releaseResources();
}

void MultiMeterRenderer::updateDPIScaleFactor()
{
    if (!initialised.get()) { return; }

    MeterManager::updateDPIScaleFactor();
}

void MultiMeterRenderer::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
    glClearColor(1.0f, 0.5f, 0.5f, 1.0f);
}

void MultiMeterRenderer::timerCallback()
{
    if (currentContext == nullptr) { return; }

    shouldUpdateGrid.set(true);
    currentContext->triggerRepaint();
}

void MultiMeterRenderer::changeListenerCallback(ChangeBroadcaster* source)
{

    if (currentContext == nullptr || !initialised.get()) { return; }

    if (auto buf = dynamic_cast<SyncBuffer*>(source))
    {

        currentContext->executeOnGLThread([this, buf](OpenGLContext& ctx) {

            InterProcessLock::ScopedLockType lk(lock);

            if (dspManager.copyNewBufferToGPUMemory(*buf, 0)) {

                //Bisognerebbe aggiungere dei controlli sugli input in modo che non vadano oltre le dimensioni degli ssbo
                //dspManager.rmsComputer(0, 2, StereoFeaturesIndex::rms);
                //dspManager.highPassFilter(0, 1, StereoFeaturesIndex::hpLastSample);
                //dspManager.rmsComputer(1, 2, StereoFeaturesIndex::postHpRms);
                //dspManager.magnitudeComputer(0, 1, MAGNITUDE_INDEX, INV_MAGNITUDE_INDEX);
                //dspManager.magnitudeComputer(3, 1, POST_HP_MAGNITUDE_INDEX, POST_HP_INV_MAGNITUDE_INDEX);
                dspManager.bmsComputer(0, 1, 2);
                //dspManager.fftComputer(0, 1);
                //dspManager.magnitudeComputer(2, 1, 0, 1);

            }

        }, false);
    }

}

void MultiMeterRenderer::drawFps()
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

void MultiMeterRenderer::drawNewFrame()
{
    if (shouldUpdateGrid.compareAndSetBool(false, true)) {
        InterProcessLock::ScopedLockType lk(lock);
        rdSimulator.updateGrid();
    }

    clear();

    MeterManager::draw();

}

void MultiMeterRenderer::drawErrorPage(NormalizedCorners corners, Colour c)
{
    glBegin(GL_LINES);
    glColor3f(c.getFloatRed(), c.getFloatGreen(), c.getFloatBlue());
    glVertex2f(corners.L, corners.D);
    glVertex2f(corners.R, corners.U);
    glVertex2f(corners.L, corners.U);
    glVertex2f(corners.R, corners.D);
    glEnd(); 
}