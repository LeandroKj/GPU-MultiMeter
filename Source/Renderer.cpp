#pragma once
#include "Renderer.h"

#include "Utilities.h"
#include "DSPManager.h"
#include "GPUMemoryManager.h"
#include "MetersManager.h"

using namespace juce::gl;

//DSPManager==========================

MultiMeterRenderer::MultiMeterRenderer(MultiMeterAudioProcessor& p)
    : processor(p)
{
    static_assert(  GPU_BUFFER_SIZE >= 64
                &&  (GPU_BUFFER_SIZE & (GPU_BUFFER_SIZE - 1)) == 0);

}

MultiMeterRenderer::~MultiMeterRenderer()
{
    if(auto c = OpenGLContext::getCurrentContext()) 
        c->detach();

}

void MultiMeterRenderer::newOpenGLContextCreated()
{
    OpenGLContext* currentContext = OpenGLContext::getCurrentContext();

    if (currentContext == nullptr) return;

    //startTimerHz(50);
    currentContext->setContinuousRepainting(true);
    currentContext->setSwapInterval(0);
    //thread = std::make_unique<EditorThread>(*currentContext);
    //thread->startThread(Thread::Priority::high);
    MeterManager::setContext(currentContext);

    bool ok = true;

    //SSBO================================
    GPUMemoryManager::addSSBO(GPU_BUFFER_SIZE * 5, SSBOType::audioSource);
    GPUMemoryManager::addSSBO(16, SSBOType::features);                    
    GPUMemoryManager::addSSBO(GPU_BUFFER_SIZE * 2, SSBOType::twiddles);       
    GPUMemoryManager::addSSBO(4 * GPU_BUFFER_SIZE, SSBOType::fftaux);

    ok = ok && GPUMemoryManager::ok();

    //Meter============================
    MeterManager::addMeter("../../Source/shaders/Vertex.vert"
                                , "../../Source/shaders/Waveform.frag"
                                , -1.0f, -1.0f
                                , 800, 300);
    MeterManager::addMeter("../../Source/shaders/Vertex.vert"
                                , "../../Source/shaders/Debug.frag"
                                , -1.0f, 0.0f
                                , 800, 300);
    MeterManager::addMeter("../../Source/shaders/Vertex.vert"
                                , "../../Source/shaders/RMS.frag"
                                , 0.9f, -1.0f
                                , 30, 350);

    //Computers========================
    ok = ok && DSPManager::initialize();

    initialised.set(ok);

    //Deve stare dopo che initialised diventa true
    updateDPIScaleFactor();
}

void MultiMeterRenderer::renderOpenGL()
{
    //return;
    if (OpenGLContext::getCurrentContext() == nullptr) return;

    using namespace juce::gl;
    if (!initialised.get())
    { 
        drawErrorPage(NormalizedCorners(-1.0f, 1.0f, 1.0f, -1.0f));
        return;
    }

    frames++;

    //Sincronizzazione tra thread audio e thread OpenGL
    SyncInfo syncInfo = processor.getReadChannelSyncInfo();


    //Qui la logica sarebbe che se il frame è già stato letto, non si eseguono le compute shader di DSP
    if (syncInfo.chPtr != nullptr) {

        copyBufferToGPUMemory(syncInfo);

        //Bisognerebbe aggiungere dei controlli sugli input in modo che non vadano oltre le dimensioni degli ssbo
        DSPManager::rmsComputer(0, RMS_INDEX, exp(-1.0f / (FPS * RT)));
        DSPManager::magnitudeComputer(0, 1, MAGNITUDE_INDEX, INV_MAGNITUDE_INDEX);
        DSPManager::gainApplier(0, 2, INV_MAGNITUDE_INDEX);
        DSPManager::highPassFilter(2, 3, LAST_SAMPLE_INDEX);
        DSPManager::magnitudeComputer(3, 1, POST_HP_MAGNITUDE_INDEX, POST_HP_INV_MAGNITUDE_INDEX);
        DSPManager::fftComputer(0, 1);

    }

    clear();

    MeterManager::draw();

    drawFps();

    //drawErrorPage();

}

void MultiMeterRenderer::openGLContextClosing()
{
    //deve stare all'inizio
    initialised.set(false);

    //Meter=========
    MeterManager::reset();

    //SSBO=============
    GPUMemoryManager::reset();

    //Computers========
    DSPManager::reset();
}

void MultiMeterRenderer::updateDPIScaleFactor()
{
    if (!initialised.get()) { return; }

    MeterManager::updateDPIScaleFactor();
}

void MultiMeterRenderer::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
    glClearColor(0.5f, 0.5f, 0.5f, 1.0f);
}

void MultiMeterRenderer::copyBufferToGPUMemory(const SyncInfo& info)
{
    GPUMemoryManager::bindSSBO(SSBOType::audioSource);
    unsigned int numBytes = jmin(GPU_BUFFER_SIZE_BYTES, (unsigned int)sizeof(float) * info.numSamples);
    glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, numBytes, info.chPtr);
    processor.setLastReadChannel(info.rdCh);
    MeterManager::wFrameCount = info.wCount;
    MeterManager::rFrameCount = info.rCount;
}

void MultiMeterRenderer::drawFps()
{
    if (frames % 60 == 0)
    {
        auto snap = Time::getMillisecondCounter();
        fps = 60.0f * 1000.0f / (float)(snap - lastSnap);
        lastSnap = snap;
    }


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

void MultiMeterRenderer::drawErrorPage(NormalizedCorners corners, Colour c)
{
    //clear();
    glBegin(GL_LINES);
    glColor3f(c.getFloatRed(), c.getFloatGreen(), c.getFloatBlue());
    glVertex2f(corners.L, corners.D);
    glVertex2f(corners.R, corners.U);
    glVertex2f(corners.L, corners.U);
    glVertex2f(corners.R, corners.D);
    glEnd(); 
}

