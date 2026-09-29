#pragma once
#include "Renderer.h"

#include "Utilities.h"
#include "GPUAudioProcessor.h"
#include "GPUMemory.h"
#include "MetersManager.h"

using namespace juce::gl;

MultiMeterRenderer::MultiMeterRenderer(SyncBuffer& buf)
    : dspManager(buf, gpuMemory)
    , rdSimulator(gpuMemory)
    , lock("render-dsp-lock")
{
    static_assert(  GPU_BUFFER_SIZE >= 128
                &&  (GPU_BUFFER_SIZE & (GPU_BUFFER_SIZE - 1)) == 0);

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

    startTimerHz(FPS);

    //currentContext->setContinuousRepainting(true);
    currentContext->setSwapInterval(0);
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
    MeterManager::addMeter("../../Source/shaders/Vertex.vert"
                                , "../../Source/shaders/Grid.frag"
                                , -1.0f, -1.0f
                                , 800, 600);

    //GPUAudioProcessor========================
    initialised.set(dspManager.initialize() && rdSimulator.initialize(5, 5));

    //Deve stare dopo che initialised diventa true
    updateDPIScaleFactor();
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

    DBG("Frame n " + frames);

    frames++;

    drawNewFrame();
}

void MultiMeterRenderer::openGLContextClosing()
{
    //deve stare all'inizio
    initialised.set(false);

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

    currentContext->executeOnGLThread([this](OpenGLContext& ctx) {

        InterProcessLock::ScopedLockType lk(lock);

        ctx.triggerRepaint();

        }, true);
}

void MultiMeterRenderer::changeListenerCallback(ChangeBroadcaster* source)
{
    if (currentContext == nullptr || !currentContext->isActive()) { return; }



    lock.enter();
    currentContext->executeOnGLThread([this](OpenGLContext& ctx) {

        processNewBlock();

        }, true);
    lock.exit();

}

void MultiMeterRenderer::processNewBlock()
{
    //Sincronizzazione tra thread audio e thread OpenGL
    //Qui la logica sarebbe che se il frame è già stato letto, non si eseguono le compute shader di DSP
    if (dspManager.copyNewBufferToGPUMemory(0)) {

        //Bisognerebbe aggiungere dei controlli sugli input in modo che non vadano oltre le dimensioni degli ssbo
        dspManager.rmsComputer(0, 2, StereoFeaturesIndex::rms);
        dspManager.highPassFilter(0, 1, StereoFeaturesIndex::hpLastSample);
        dspManager.rmsComputer(1, 2, StereoFeaturesIndex::postHpRms);
        //dspManager.magnitudeComputer(0, 1, MAGNITUDE_INDEX, INV_MAGNITUDE_INDEX);
        //dspManager.magnitudeComputer(3, 1, POST_HP_MAGNITUDE_INDEX, POST_HP_INV_MAGNITUDE_INDEX);
        //dspManager.fftComputer(0, 2);

    }
}

void MultiMeterRenderer::drawFps()
{
    auto snap = Time::getMillisecondCounter();
    fps = FPS * 1000.0f / (float)(snap - lastSnap);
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
    if (shouldUpdateGrid.compareAndSetBool(false, true)) { rdSimulator.updateGrid(); }

    clear();

    MeterManager::draw();

    drawFps();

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