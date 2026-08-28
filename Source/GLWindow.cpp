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
void MeterManager::addMeter(const std::string& vertexFilepath, const std::string& fragmentFilepath
                                , float normX, float normY
                                , float width, float height)
{
    meters.emplace_back(std::make_unique<Meter>(*contextPtr, vertexFilepath, fragmentFilepath));
    int idx = meters.size() - 1;
    meters[idx]->setNormalizedPosition(normX, normY);
    meters[idx]->setSize(width, height);

}

void MeterManager::reset()
{
    while (meters.size() != 0)
    {
        meters[0].reset();
        meters.erase(meters.begin());
    }

}

void MeterManager::updateDPIScaleFactor()
{
    for (int i = 0; i < meters.size(); i++)
    {
        meters[i]->updateDPIScaleFactor();
    }

}

void MeterManager::draw()
{
    for (int i = 0; i < meters.size(); i++)
    {
        meters[i]->draw();
    }

}

void MeterManager::setContext(OpenGLContext* context)
{
    contextPtr = context;

}

OpenGLContext* MeterManager::contextPtr = nullptr;
std::vector<std::unique_ptr<Meter>> MeterManager::meters;


//Meter====================================
Meter::Meter(const OpenGLContext& context, const std::string& vertexFilepath, const std::string& fragmentFilepath)
    : screenShaderProgram(context)
    , parentComponent(context.getTargetComponent())

{
    screenShaderProgram.addVertexShader(ComputeShaderProgram::readShader(vertexFilepath));
    screenShaderProgram.addFragmentShader(ComputeShaderProgram::readShader(fragmentFilepath));
    screenShaderProgram.link();

}

Meter::~Meter() {}

void Meter::draw()
{
    using namespace juce::gl;

    if (parentComponent == nullptr) { return; }

    screenShaderProgram.use();

    screenShaderProgram.setUniformMat3("u_NormalizationMatrix", normMatrix.getRawDataPointer(), 1, true);

    drawQuad(corners);

}

void Meter::setSize(float w, float h) {

    size[0] = w;
    size[1] = h;
    updateNormalizationMatrix();
}

void Meter::setNormalizedPosition(float x, float y)
{
    corners.L = x;
    corners.D = y;
    updateNormalizationMatrix();
}

void Meter::updateDPIScaleFactor()
{
    if (parentComponent == nullptr) { return; }
    DPIScaleFactor = parentComponent->getPeer()->getPlatformScaleFactor();
    updateNormalizationMatrix();
}

void Meter::updateNormalizationMatrix()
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

void Meter::drawQuad(const NormalizedCorners corn)
{
    glBegin(GL_QUADS);
    glVertex2f(corn.L, corn.U);
    glVertex2f(corn.R, corn.U);
    glVertex2f(corn.R, corn.D);
    glVertex2f(corn.L, corn.D);
    glEnd();

}

//DSPManager==========================
bool DSPManager::initialize()
{
    bool ok = true;

    ok = ok && addUnit(rmsComputerUnit, "../../Source/shaders/RmsComputer.comp");

    ok = ok && addUnit(partialPeakFinderUnit, "../../Source/shaders/PartialPeakFinder.comp");

    ok = ok && addUnit(gainApplierUnit, "../../Source/shaders/GainApplier.comp");

    ok = ok && addUnit(highPassFilterUnit, "../../Source/shaders/HighPassFilter.comp");

    return ok;
}

bool DSPManager::addUnit(std::shared_ptr<ComputeShaderProgram>& ptr, const std::string& filepath)
{
    ptr = std::make_unique<ComputeShaderProgram>();
    return ptr->createFromFilepath(filepath);
}


void DSPManager::highPassFilter(const unsigned int srcBufferIndex, const unsigned int destBufferIndex)
{
    highPassFilterUnit->setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
    highPassFilterUnit->setUniform1ui("u_DestBufferIndex", destBufferIndex);
    highPassFilterUnit->compute(GPU_BUFFER_SIZE, 1, 1);
}

void DSPManager::gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const float gain)
{
    gainApplierUnit->setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
    gainApplierUnit->setUniform1ui("u_DestBufferIndex", destBufferIndex);
    gainApplierUnit->setUniform1i("u_FeatureIndex", -1);
    gainApplierUnit->setUniform1f("u_Gain", gain);
    gainApplierUnit->compute(GPU_BUFFER_SIZE, 1, 1);
}

void DSPManager::gainApplier(const unsigned int srcBufferIndex, const unsigned int destBufferIndex, const unsigned int featureIndex)
{
    gainApplierUnit->setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
    gainApplierUnit->setUniform1ui("u_DestBufferIndex", destBufferIndex);
    gainApplierUnit->setUniform1i("u_FeatureIndex", int(featureIndex));
    gainApplierUnit->compute(GPU_BUFFER_SIZE, 1, 1);
}

void DSPManager::magnitudeComputer(const unsigned int srcBufferIndex, const unsigned int auxBufferIndex, const unsigned int magnitudeIndex, const unsigned int inverseMagnitudeIndex)
{
    for (int numGroups = GPU_BUFFER_SIZE / (2); numGroups > 0; numGroups /= 2)
    {
        //Al posto di sta storia dell'u_Init servirebbe una dsp unit apposta per copiare un buffer in un altro

        partialPeakFinderUnit->setUniform1f("u_Init", float(numGroups == (GPU_BUFFER_SIZE / 2)));
        partialPeakFinderUnit->setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
        partialPeakFinderUnit->setUniform1ui("u_AuxBufferIndex", auxBufferIndex);
        partialPeakFinderUnit->setUniform1ui("u_MagnitudeIndex", magnitudeIndex);
        partialPeakFinderUnit->setUniform1ui("u_InverseMagnitudeIndex", inverseMagnitudeIndex);
        partialPeakFinderUnit->compute(numGroups, 1, 1);
    }

}

void DSPManager::rmsComputer(const unsigned int srcBufferIndex, const unsigned int rmsIndex, const float alpha)
{
    rmsComputerUnit->setUniform1ui("u_Quantums", 1 << 10);
    rmsComputerUnit->setUniform1f("u_Alpha", alpha);
    rmsComputerUnit->setUniform1ui("u_SrcBufferIndex", srcBufferIndex);
    rmsComputerUnit->setUniform1ui("u_RMSIndex", rmsIndex);
    rmsComputerUnit->compute(1, 1, 1);
}

void DSPManager::reset()
{
    rmsComputerUnit.reset();
    partialPeakFinderUnit.reset();
    gainApplierUnit.reset();
    highPassFilterUnit.reset();

}

std::shared_ptr<ComputeShaderProgram> DSPManager::rmsComputerUnit;
std::shared_ptr<ComputeShaderProgram> DSPManager::partialPeakFinderUnit;
std::shared_ptr<ComputeShaderProgram> DSPManager::gainApplierUnit;
std::shared_ptr<ComputeShaderProgram> DSPManager::highPassFilterUnit;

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
    rmsComputer = std::make_unique<ComputeShaderProgram>();
    ok = ok && rmsComputer->createFromFilepath("../../Source/shaders/RmsComputer.comp");

    partialLocalPeakFinder = std::make_unique<ComputeShaderProgram>();
    ok = ok && partialLocalPeakFinder->createFromFilepath("../../Source/shaders/PartialPeakFinder.comp");

    envelopeDivider = std::make_unique<ComputeShaderProgram>();
    ok = ok && envelopeDivider->createFromFilepath("../../Source/shaders/GainApplier.comp");

    highPassFilter = std::make_unique<ComputeShaderProgram>();
    ok = ok && highPassFilter->createFromFilepath("../../Source/shaders/HighPassFilter.comp");

    ok = ok && DSPManager::initialize();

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

        //Cose da fare domani 
        // 4. Ergo finire il brightness calculator
        // 5. Implementare una migliore gestione degli errori con relative error pages
        // Organizzare tutto in vari file non monoloitci divisi tra .h e .cpp
        // 6. Fare un export carino e mandare al presti con I vari dubbi????

        //Bisognerebbe aggiungere dei controlli sugli input in modo che non vadano oltre le dimensioni degli ssbo
        DSPManager::rmsComputer(0, RMS_INDEX, exp(-1.0f / (FPS * RT)));
        DSPManager::magnitudeComputer(0, 1, MAGNITUDE_INDEX, INV_MAGNITUDE_INDEX);
        DSPManager::gainApplier(0, 2, INV_MAGNITUDE_INDEX);
        DSPManager::highPassFilter(0, 2);
        DSPManager::magnitudeComputer(2, 1, 3u, 4u);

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
    rmsComputer.reset();
    partialLocalPeakFinder.reset();
    envelopeDivider.reset();
    highPassFilter.reset();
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

