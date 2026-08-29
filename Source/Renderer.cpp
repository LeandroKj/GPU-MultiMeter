#pragma once
#include "Renderer.h"

#include "Utilities.h"
#include "DSPManager.h"
#include "GPUMemoryManager.h"
#include "MetersManager.h"

//DSPManager==========================

MultiMeterRenderer::MultiMeterRenderer(MultiMeterAudioProcessor& p)
    : processor(p)
{}

MultiMeterRenderer::~MultiMeterRenderer()
{}

void MultiMeterRenderer::newOpenGLContextCreated()
{
    OpenGLContext* context = OpenGLContext::getCurrentContext();

    context->setContinuousRepainting(true);
    context->setSwapInterval(0);
    MeterManager::setContext(context);

    //SSBO================================
    GPUMemoryManager::addSSBO(GPU_BUFFER_SIZE * 5, true); //Questo è il buffer dove viene passato l'audio buffer
    GPUMemoryManager::addSSBO(8);
    GPUMemoryManager::addSSBO(GPU_BUFFER_SIZE * 3);
    GPUMemoryManager::addSSBO(2);

    //Meter============================
    MeterManager::addMeter("../../Source/shaders/Vertex.vert"
                                , "../../Source/shaders/Waveform.frag"
                                , -1.0f, -1.0f
                                , 800, 300);
    MeterManager::addMeter("../../Source/shaders/Vertex.vert"
                                , "../../Source/shaders/Brightness.frag"
                                , -1.0f, 0.0f
                                , 800, 300);
    MeterManager::addMeter("../../Source/shaders/Vertex.vert"
                                , "../../Source/shaders/RMS.frag"
                                , 0.9f, -1.0f
                                , 30, 350);

    //Computers========================
    bool ok = DSPManager::initialize();

    initialised.set(ok);

    //Deve stare dopo che initialised diventa true
    updateDPIScaleFactor();
}

void MultiMeterRenderer::renderOpenGL()
{
    using namespace juce::gl;
    if (!initialised.get())
    { 
        drawErrorPage(NormalizedCorners(-1.0f, 1.0f, 1.0f, -1.0f));
        return;
    }


    //Sincronizzazione tra thread audio e thread OpenGL
    SyncInfo syncInfo = processor.getReadChannelSyncInfo();


    if (syncInfo.chPtr != nullptr) {

        //Qui la logica sarebbe che se il frame è già stato letto, non si eseguono le compute shader di DSP

        copyBufferToGPUMemory(syncInfo);

        //Cose da fare domani 
        // 6. Fare un export carino e mandare al presti con I vari dubbi????

        //Bisognerebbe aggiungere dei controlli sugli input in modo che non vadano oltre le dimensioni degli ssbo
        DSPManager::rmsComputer(0, RMS_INDEX, exp(-1.0f / (FPS * RT)));
        DSPManager::magnitudeComputer(0, 1, MAGNITUDE_INDEX, INV_MAGNITUDE_INDEX);
        DSPManager::gainApplier(0, 2, INV_MAGNITUDE_INDEX);
        DSPManager::highPassFilter(2, 3);
        DSPManager::magnitudeComputer(3, 1, 3u, 4u);

    }

    clear();

    MeterManager::draw();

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
    gl::glClear(gl::GL_COLOR_BUFFER_BIT);
    glClearColor(0.5f, 0.5f, 0.5f, 1.0f);
}

void MultiMeterRenderer::copyBufferToGPUMemory(const SyncInfo& info)
{
    GPUMemoryManager::bindAudioSource();
    unsigned int numBytes = jmin(GPU_BUFFER_SIZE_BYTES, sizeof(float) * info.numSamples);
    glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, numBytes, info.chPtr);
    rframeCount++;
    processor.setLastReadChannel(info.rdCh);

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

