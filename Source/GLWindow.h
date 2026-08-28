#pragma once

#include <JuceHeader.h>
#include "Utilities.h"

#include "Shaders.h"
#include "SSBO.h"
#include "PluginProcessor.h"

#define GPU_BUFFER_SIZE (512)
#define GPU_BUFFER_SIZE_BYTES (sizeof(float) * GPU_BUFFER_SIZE)
#define FPS 60
#define RT 0.25f

class GPUMemoryManager
{
public:
    static unsigned int addSSBO(const unsigned int sizeInFourBytesBlocks);

    static void reset();
private:

    static unsigned int bindingsCount;

    GPUMemoryManager() = delete;
};

struct NormalizedCorners
{
    float L = 0.0f;
    float R = 0.0f;
    float U = 0.0f;
    float D = 0.0f;
};

class GPUMeter
{

public:
    GPUMeter(const OpenGLContext& context, const std::string& vertexFilepath, const std::string& fragmentFilepath)
        : screenShaderProgram(context)
        , parentComponent(context.getTargetComponent())

    {
        screenShaderProgram.addVertexShader(ComputeShaderProgram::readShader(vertexFilepath));
        screenShaderProgram.addFragmentShader(ComputeShaderProgram::readShader(fragmentFilepath));
        screenShaderProgram.link();

    }

    ~GPUMeter()
    {}

    virtual void draw()
    {
        using namespace juce::gl;

        if (parentComponent == nullptr) { return; }

        screenShaderProgram.use();

        screenShaderProgram.setUniformMat3("u_NormalizationMatrix", normMatrix.getRawDataPointer(), 1, true);

        drawQuad(corners);



    }

    void setSize(float w, float h) {

        size[0] = w;
        size[1] = h;
        updateNormalizationMatrix();
    }

    void setNormalizedPosition(float x, float y)
    {
        corners.L = x;
        corners.D = y;
        updateNormalizationMatrix();
    }

    void updateDPIScaleFactor()
    {
        if (parentComponent == nullptr) { return; }
        DPIScaleFactor = parentComponent->getPeer()->getPlatformScaleFactor();
        updateNormalizationMatrix();
    }

private:

    void updateNormalizationMatrix()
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

    inline void drawQuad(const NormalizedCorners corn)
    {
        glBegin(GL_QUADS);
        glVertex2f(corn.L, corn.U);
        glVertex2f(corn.R, corn.U);
        glVertex2f(corn.R, corn.D);
        glVertex2f(corn.L, corn.D);
        glEnd();

    }

    float size[2] = { 0.0f, 0.0f };

    NormalizedCorners corners;

    dsp::Matrix<float> normMatrix = dsp::Matrix<float>(3,3);

    OpenGLShaderProgram screenShaderProgram;

    Component* parentComponent = nullptr;

    float DPIScaleFactor;

};

class MultiMeterRenderer
    : public OpenGLRenderer
{

public:
    MultiMeterRenderer(MultiMeterAudioProcessor& p)
        : processor(p)
    {
    }

    ~MultiMeterRenderer()
    {
    }

    void newOpenGLContextCreated() override
    {
        bool ok = true;

        OpenGLContext* context = OpenGLContext::getCurrentContext();

        context->setContinuousRepainting(true);
        context->setSwapInterval(0);

        //SSBO================================
        //Un design migliore sarebbe avere una variabile statica della classe ssbo che tiene conto di quanti ce ne sono 
        // e assegna automaticamente i binding spots
        //Inoltre servirebbe semplificare semplicemente specificando quanti byte servono per l'ssbo, senza stare a fare i calcoli sui tipi,
        //tanto se non sbaglio è tutto allineato a 32 bit (controlla)
        sourceBufferSSBO = std::make_unique<SSBO<float>>(GPU_BUFFER_SIZE, 0);
        extractedFeaturesSSBO = std::make_unique<SSBO<float>>(3, 1);
        auxBufferSSBO = std::make_unique<SSBO<float>>(GPU_BUFFER_SIZE * 3, 2);
        auxDataSSBO = std::make_unique<SSBO<float>>(2, 3);

        //GPUMeter============================
        waveformDisplayer = std::make_unique<GPUMeter>(*context
                                                        , "../../Source/shaders/Vertex.vert"
                                                        , "../../Source/shaders/Waveform.frag");
        waveformDisplayer->setNormalizedPosition(-1.0f, -1.0f);
        waveformDisplayer->setSize(500,300);

        brightnessMeter = std::make_unique<GPUMeter>(*context
                                                        , "../../Source/shaders/Vertex.vert"
                                                        , "../../Source/shaders/Brightness.frag");
        brightnessMeter->setNormalizedPosition(-1.0f, -0.0f);
        brightnessMeter->setSize(500, 300);

        rmsMeter = std::make_unique<GPUMeter>(*context
                                                        , "../../Source/shaders/Vertex.vert"
                                                        , "../../Source/shaders/RMS.frag");
        rmsMeter->setNormalizedPosition(0.9f, -1.0f);
        rmsMeter->setSize(30,350);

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

    void renderOpenGL() override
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
            rmsComputer->compute(1,1,1);

            for (int numGroups = GPU_BUFFER_SIZE / (2); numGroups > 0; numGroups /= 2)
            {
                //Al posto di sta storia dell'u_Init servirebbe una shader apposta per copiare un buffer in un altro

                //Code da fare domani 
                // 3. Riorganizzare il design implementando un DSPManager, GPUMemoryManager e GPUMeterManager
                // Implementare delle compute shader generiche che elaborano buffer generici da poter riutilizzare in giro
                // Anche attraverso shaders che contengono funzioni utilities non main da linkare insieme alle shaders principali
                // 4. Ergo finire il brightness calculator
                // 5. Eliminare tutte le GLCall(x);
                // Organizzare tutto in vari file non monoloitci divisi tra .h e .cpp
                // 6. Fare un export carino e mandare al presti con I vari dubbi????
                partialLocalPeakFinder->setUniform1f("u_Init", float(numGroups == (GPU_BUFFER_SIZE / 2)));
                partialLocalPeakFinder->compute(numGroups, 1, 1);
            }
            envelopeDivider->compute(GPU_BUFFER_SIZE, 1, 1);
            highPassFilter->compute(GPU_BUFFER_SIZE, 1, 1);
        
        }

        clear();

        waveformDisplayer->draw();
        brightnessMeter->draw();
        rmsMeter->draw();

        //drawErrorPage();

    }

    void openGLContextClosing() override
    {
        //deve stare all'inizio
        initialised.set(false);

        //GPUMeter=========
        waveformDisplayer.reset();
        brightnessMeter.reset();
        rmsMeter.reset();

        //SSBO=============
        sourceBufferSSBO.reset();
        auxBufferSSBO.reset();
        auxDataSSBO.reset();
        extractedFeaturesSSBO.reset();

        //Computers========
        rmsComputer.reset();
        partialLocalPeakFinder.reset();
        envelopeDivider.reset();
        highPassFilter.reset();
    }

    void updateDPIScaleFactor()
    {
        if (!initialised.get()) { return; }

        waveformDisplayer->updateDPIScaleFactor();
        rmsMeter->updateDPIScaleFactor();
        brightnessMeter->updateDPIScaleFactor();
    }

private:

    void clear()
    {
        gl::glClear(gl::GL_COLOR_BUFFER_BIT);
        glClearColor(0.0f, 0.0f, 0.5f, 1.0f);
    }

    void copyBufferToGPUMemory(const MultiMeterAudioProcessor::SyncInfo& info)
    {
        sourceBufferSSBO->bind();
        unsigned int numBytes = jmin(GPU_BUFFER_SIZE_BYTES, sizeof(float) * info.numSamples);
        glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, numBytes, info.chPtr);
        rframeCount++;
        processor.setLastReadChannel(info.rdCh);

    }

    void drawErrorPage()
    {
        clear();
        glBegin(GL_LINES);
        glColor3f(1.0f, 1.0f, 1.0f);
        glVertex2f( -1.0f,   -1.0f);
        glVertex2f( 1.0f,   1.0f);
        glVertex2f( -1.0f,    1.0f);
        glVertex2f( 1.0f,    -1.0f);
        glEnd();
    }

    //SSBO
    std::unique_ptr<SSBO<float>> sourceBufferSSBO;
    std::unique_ptr<SSBO<float>> auxBufferSSBO;
    std::unique_ptr<SSBO<float>> auxDataSSBO;
    std::unique_ptr<SSBO<float>> extractedFeaturesSSBO;

    //GPUMeter
    std::unique_ptr<GPUMeter> waveformDisplayer;
    std::unique_ptr<GPUMeter> brightnessMeter;
    std::unique_ptr<GPUMeter> rmsMeter;


    //Compute shaders
    std::unique_ptr<ComputeShaderProgram> rmsComputer;
    std::unique_ptr<ComputeShaderProgram> partialLocalPeakFinder;
    std::unique_ptr<ComputeShaderProgram> envelopeDivider;
    std::unique_ptr<ComputeShaderProgram> highPassFilter;

    MultiMeterAudioProcessor& processor;

    float wframeCount = 0.0f;//temp
    float rframeCount = 0.0f;//temp

    Atomic<bool> initialised = false;

};



//class GLAudioWindow
//{
//public:
//
//    GLAudioWindow(GLFWwindow* wndptr)
//        : vb(positions, sizeof(positions))
//        , ib(indices, sizeof(indices) / sizeof(*indices))
//        //Serve una funzione dedicata per compilare le shader
//        , screenShader("../../Source/shaders/Vertex.vert", "../../Source/shaders/Fragment.frag")
//        , sourceBufferSSBO(2 * 512)
//        , windowPtr(wndptr)
//    {
//        glfwGetWindowSize(windowPtr, &W, &H);
//
//        start = clock();
//        next_time = start + CLOCKS_PER_SEC;
//
//        layout.push<float>(2);
//        va.addBuffer(vb, layout);
//
//        sourceBufferSSBO.bind(2);
//        audioPtr = glMapBuffer(GL_SHADER_STORAGE_BUFFER, GL_READ_WRITE); //Funziona perchè sourceBufferSSBO è già bindato
//        jassert(audioPtr != nullptr);
//    }
//
//    ~GLAudioWindow()
//    {
//
//    }
//    
//    static GLFWwindow* createWindow(int WID, int HEI)
//    {
//        GLFWwindow* window;
//
//        /* Initialize the library */
//        if (!glfwInit())
//            return false;
//
//
//        /* Create a windowed mode window and its OpenGL context */
//        const char* windowName = "MultiMeter";
//        window = glfwCreateWindow(WID, HEI, windowName, NULL, NULL);
//        if (!window)
//        {
//            glfwTerminate();
//            return nullptr;
//        }
//
//        /* Make the window's context current */
//        glfwMakeContextCurrent(window);
//
//        glfwSwapInterval(0);
//
//        if (glewInit() != GLEW_OK)
//        {
//            //std::cout << "Errore con Glew!!!";
//        }
//
//        std::cout << glGetString(GL_VERSION) << std::endl;
//
//
//        GLCall(glEnable(GL_BLEND));
//        GLCall(glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA));
//        GLCall(glBlendEquation(GL_MAX));
//
//        return window;
//    }
//
//
//    void draw()
//    {
//        /* Render here */
//        renderer.clear();
//
//
//        float secs = float(clock() - start) / CLOCKS_PER_SEC;
//
//
//        if (clock() > next_time) {
//            /*calculateGridShader.compute(GRID_W, GRID_H, 1);
//            updateGridShader.compute(GRID_W, GRID_H, 1);*/
//            next_time += 0.0005 * CLOCKS_PER_SEC;
//            //std::cout << "Update!\n";
//        }
//
//        screenShader.setUniform1f("u_Time", secs);
//        screenShader.setUniform2f("u_ScreenSize", W, H);
//        renderer.draw(va, ib, screenShader);
//
//        /* Swap front and back buffers */
//        glfwSwapBuffers(windowPtr);
//
//        /* Poll for and process events */
//        glfwPollEvents();
//    }
//
//    void copyAudioBufferToGPUMemory(const AudioBuffer<float>& buffer)
//    {
//        //PER ORA è SOLO MONO!!!!
//        auto bufferData = buffer.getArrayOfReadPointers();
//        memmove(audioPtr, bufferData[0], 4 * 480);
//    }
//
//private:
//
//    GLFWwindow* windowPtr;
//    void* audioPtr;
//
//    float positions[8] = {
//        -1.0f,  -1.0f,
//        1.0f,   -1.0f,
//        1.0f,   1.0f,
//        -1.0f,  1.0f,
//    };
//
//    unsigned int indices[6] = {
//
//        0,  1,  2,
//        0,  2,  3
//    };
//
//    VertexArray va;
//    VertexBuffer vb;
//    VertexBufferLayout layout;
//    IndexBuffer ib;
//
//    ScreenShader screenShader;
//    SSBO<float> sourceBufferSSBO;
//    
//    Renderer renderer;
//
//    clock_t start, next_time;
//
//    int W, H;
//};




//OLD STUFF

/*ComputeShader initShader("../../Source/shaders/initComp.comp");
ComputeShader updateGridShader("../../Source/shaders/updateGrid.comp");
ComputeShader calculateGridShader("../../Source/shaders/calculateGrid.comp");*/

//Forse sarebbe meglio se la griglia fosse semplicemente una stringa di bit
/*SSBO<unsigned int> GOLGrid(GRID_H * GRID_W * 4);
GOLGrid.bind(0);

SSBO<unsigned int> GOLGridInfo(3);
GOLGridInfo.bind(1);*/


/*initShader.setUniform3ui("u_GridInfo", GRID_W, GRID_H, GRID_W * GRID_H);
initShader.setUniform1i("u_Time", clock());
initShader.compute(GRID_W, GRID_H, 1);*/


//Texture texture("../../Resources/textures/Fototessera.jpg");

//Questi due numeri devono coincidere perchè indicano lo slot a cui è legata la texture
/*texture.bind(0);
screenShader.setUniform1i("u_Texture", 0);*/