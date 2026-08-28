#pragma once
#include "GLWindow.h"

#include "Utilities.h"

//GPUMemoryManager========================
unsigned int GPUMemoryManager::addSSBO(const unsigned int sizeInFourBytesBlocks, const bool isAudioSource = false)
{
    SSBOs.emplace_back(std::make_unique<SSBO<float>>(sizeInFourBytesBlocks, bindingsCount));

    if (isAudioSource) { audioSourceBinding = bindingsCount; }

    return bindingsCount++;
}

void GPUMemoryManager::reset()
{
    while (SSBOs.size() != 0)
    {
        SSBOs[0].reset();
        SSBOs.erase(SSBOs.begin());
    }

    bindingsCount = 0;
}

bool GPUMemoryManager::bindAudioSource()
{
    if (audioSourceBinding < 0 || audioSourceBinding >= bindingsCount) { return false; }
    if (SSBOs[audioSourceBinding].get() == nullptr) { return false; }
    SSBOs[audioSourceBinding]->bind();
    return true;
}

unsigned int GPUMemoryManager::bindingsCount = 0;
int GPUMemoryManager::audioSourceBinding = -1;
std::vector<std::unique_ptr<SSBO<float>>> GPUMemoryManager::SSBOs;

//MetersManager===========================
void GPUMetersManager::addMeter(const std::string& vertexFilepath, const std::string& fragmentFilepath
                                , float normX, float normY
                                , float width, float height)
{
    meters.emplace_back(std::make_unique<GPUMeter>(*contextPtr, vertexFilepath, fragmentFilepath));
    int idx = meters.size() - 1;
    meters[idx]->setNormalizedPosition(normX, normY);
    meters[idx]->setSize(width, height);

}

void GPUMetersManager::reset()
{
    while (meters.size() != 0)
    {
        meters[0].reset();
        meters.erase(meters.begin());
    }

}

void GPUMetersManager::updateDPIScaleFactor()
{
    for (int i = 0; i < meters.size(); i++)
    {
        meters[i]->updateDPIScaleFactor();
    }

}

void GPUMetersManager::draw()
{
    for (int i = 0; i < meters.size(); i++)
    {
        meters[i]->draw();
    }

}

void GPUMetersManager::setContext(OpenGLContext* context)
{
    contextPtr = context;

}

OpenGLContext* GPUMetersManager::contextPtr = nullptr;
std::vector<std::unique_ptr<GPUMeter>> GPUMetersManager::meters;


//GPUMeter====================================
GPUMeter::GPUMeter(const OpenGLContext& context, const std::string& vertexFilepath, const std::string& fragmentFilepath)
    : screenShaderProgram(context)
    , parentComponent(context.getTargetComponent())

{
    screenShaderProgram.addVertexShader(ComputeShaderProgram::readShader(vertexFilepath));
    screenShaderProgram.addFragmentShader(ComputeShaderProgram::readShader(fragmentFilepath));
    screenShaderProgram.link();

}

GPUMeter::~GPUMeter() {}

void GPUMeter::draw()
{
    using namespace juce::gl;

    if (parentComponent == nullptr) { return; }

    screenShaderProgram.use();

    screenShaderProgram.setUniformMat3("u_NormalizationMatrix", normMatrix.getRawDataPointer(), 1, true);

    drawQuad(corners);

}

void GPUMeter::setSize(float w, float h) {

    size[0] = w;
    size[1] = h;
    updateNormalizationMatrix();
}

void GPUMeter::setNormalizedPosition(float x, float y)
{
    corners.L = x;
    corners.D = y;
    updateNormalizationMatrix();
}

void GPUMeter::updateDPIScaleFactor()
{
    if (parentComponent == nullptr) { return; }
    DPIScaleFactor = parentComponent->getPeer()->getPlatformScaleFactor();
    updateNormalizationMatrix();
}

void GPUMeter::updateNormalizationMatrix()
{

    //Sarebbe meglio se la gestione della matrice fosse in un file separato con una funzione che poi tutte le fragmentShader chiamano
    //Oppure ancora meglio in Vertex.vert
    if (parentComponent == nullptr) { return; }

    float W = (float)(parentComponent->getWidth()) * DPIScaleFactor;
    float H = (float)(parentComponent->getHeight()) * DPIScaleFactor;

    corners.R = corners.L + 2.0f * size[0] / W;
    corners.U = corners.D + 2.0f * size[1] / H;

    float transMatrixData[9] = { 1.0f, 0.0f,    -((1.0f + corners.L) * W * 0.5),
                                0.0f, 1.0f,     -((1.0f + corners.D) * H * 0.5),
                                0.0f, 0.0f,     1.0f };

    float scaleMatrixData[9] = { 1.0f / size[0],    0.0f,           0.0f,
                                    0.0f,              1.0f / size[1], 0.0f,
                                    0.0f,              0.0f,           1.0f };

    normMatrix = dsp::Matrix<float>(3, 3, scaleMatrixData) * dsp::Matrix<float>(3, 3, transMatrixData);

}

void GPUMeter::drawQuad(const NormalizedCorners corn)
{
    glBegin(GL_QUADS);
    glVertex2f(corn.L, corn.U);
    glVertex2f(corn.R, corn.U);
    glVertex2f(corn.R, corn.D);
    glVertex2f(corn.L, corn.D);
    glEnd();

}

MultiMeterRenderer::MultiMeterRenderer(MultiMeterAudioProcessor& p)
    : processor(p)
{}

MultiMeterRenderer::~MultiMeterRenderer()
{}

void MultiMeterRenderer::newOpenGLContextCreated()
{
    bool ok = true;

    OpenGLContext* context = OpenGLContext::getCurrentContext();

    context->setContinuousRepainting(true);
    context->setSwapInterval(0);
    GPUMetersManager::setContext(context);

    //SSBO================================
    GPUMemoryManager::addSSBO(GPU_BUFFER_SIZE, true); //Questo è il buffer dove viene passato l'audio buffer
    GPUMemoryManager::addSSBO(3);
    GPUMemoryManager::addSSBO(GPU_BUFFER_SIZE * 3);
    GPUMemoryManager::addSSBO(2);

    //GPUMeter============================
    GPUMetersManager::addMeter("../../Source/shaders/Vertex.vert"
                                , "../../Source/shaders/Waveform.frag"
                                , -1.0f, -1.0f
                                , 500, 300);
    GPUMetersManager::addMeter("../../Source/shaders/Vertex.vert"
                                , "../../Source/shaders/Brightness.frag"
                                , -1.0f, 0.0f
                                , 500, 300);
    GPUMetersManager::addMeter("../../Source/shaders/Vertex.vert"
                                , "../../Source/shaders/RMS.frag"
                                , 0.9f, -1.0f
                                , 30, 350);

    //Computers========================
    rmsComputer = std::make_unique<ComputeShaderProgram>();
    ok = ok && rmsComputer->createFromFilepath("../../Source/shaders/RmsComputer.comp");

    partialLocalPeakFinder = std::make_unique<ComputeShaderProgram>();
    ok = ok && partialLocalPeakFinder->createFromFilepath("../../Source/shaders/PartialLocalPeakFinder.comp");

    //Per come è costruita la classe ora, attaccare una shader a un programma equivale a leggerla e compilarla,
    // devi implementare una sorta di banca di shaders che poi attacchi a piacere ai programmi,
    // dato che per esempio ti servirà in molti posti diversi un filtro o un envelope follower.
    //partialLocalPeakFinder->addComputeShader("../../Source/shaders/LocalPeaksFinder.comp");
    //partialLocalPeakFinder->addComputeShader("../../Source/shaders/EnvelopeFollower.comp");

    envelopeDivider = std::make_unique<ComputeShaderProgram>();
    ok = ok && envelopeDivider->createFromFilepath("../../Source/shaders/EnvelopeDivider.comp");

    highPassFilter = std::make_unique<ComputeShaderProgram>();
    ok = ok && highPassFilter->createFromFilepath("../../Source/shaders/HighPassFilter.comp");

    initialised.set(ok);

    //Deve stare dopo che initialised diventa true
    updateDPIScaleFactor();
}

void MultiMeterRenderer::renderOpenGL()
{
    using namespace juce::gl;

    if (!initialised.get()) { drawErrorPage(); return; }


    //Sincronizzazione tra thread audio e thread OpenGL
    MultiMeterAudioProcessor::SyncInfo syncInfo = processor.getReadChannelSyncInfo();


    if (syncInfo.chPtr != nullptr) {

        //Qui la logica sarebbe che se il frame è già stato letto, non si eseguono le compute shader di DSP

        copyBufferToGPUMemory(syncInfo);

        rmsComputer->setUniform1ui("u_Quantums", 1 << 10);
        rmsComputer->setUniform1f("u_Alpha", exp(-1.0f / (FPS * RT)));
        rmsComputer->compute(1, 1, 1);

        for (int numGroups = GPU_BUFFER_SIZE / (2); numGroups > 0; numGroups /= 2)
        {
            //Al posto di sta storia dell'u_Init servirebbe una shader apposta per copiare un buffer in un altro

            //Code da fare domani 
            // 3. Riorganizzare il design implementando un DSPManager, GPUMemoryManager e GPUMeterManager
            // Implementare delle compute shader generiche che elaborano buffer generici da poter riutilizzare in giro
            // Anche attraverso shaders che contengono funzioni utilities non main da linkare insieme alle shaders principali
            // 4. Ergo finire il brightness calculator
            // 5. Implementare una migliore gestione degli errori con relative error pages
            // Organizzare tutto in vari file non monoloitci divisi tra .h e .cpp
            // 6. Fare un export carino e mandare al presti con I vari dubbi????
            partialLocalPeakFinder->setUniform1f("u_Init", float(numGroups == (GPU_BUFFER_SIZE / 2)));
            partialLocalPeakFinder->compute(numGroups, 1, 1);
        }
        envelopeDivider->compute(GPU_BUFFER_SIZE, 1, 1);
        highPassFilter->compute(GPU_BUFFER_SIZE, 1, 1);

    }

    clear();

    GPUMetersManager::draw();

    //drawErrorPage();

}

void MultiMeterRenderer::openGLContextClosing()
{
    //deve stare all'inizio
    initialised.set(false);

    //GPUMeter=========
    GPUMetersManager::reset();

    //SSBO=============
    GPUMemoryManager::reset();

    //Computers========
    rmsComputer.reset();
    partialLocalPeakFinder.reset();
    envelopeDivider.reset();
    highPassFilter.reset();
}

void MultiMeterRenderer::updateDPIScaleFactor()
{
    if (!initialised.get()) { return; }

    GPUMetersManager::updateDPIScaleFactor();
}

void MultiMeterRenderer::clear()
{
    gl::glClear(gl::GL_COLOR_BUFFER_BIT);
    glClearColor(0.0f, 0.0f, 0.5f, 1.0f);
}

void MultiMeterRenderer::copyBufferToGPUMemory(const MultiMeterAudioProcessor::SyncInfo& info)
{
    GPUMemoryManager::bindAudioSource();
    unsigned int numBytes = jmin(GPU_BUFFER_SIZE_BYTES, sizeof(float) * info.numSamples);
    glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, numBytes, info.chPtr);
    rframeCount++;
    processor.setLastReadChannel(info.rdCh);

}

void MultiMeterRenderer::drawErrorPage()
{
    clear();
    glBegin(GL_LINES);
    glColor3f(1.0f, 1.0f, 1.0f);
    glVertex2f(-1.0f, -1.0f);
    glVertex2f(1.0f, 1.0f);
    glVertex2f(-1.0f, 1.0f);
    glVertex2f(1.0f, -1.0f);
    glEnd();
}
