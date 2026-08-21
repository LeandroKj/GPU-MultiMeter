#pragma once

#include <JuceHeader.h>
#include "Utilities.h"

#include "Shaders.h"
//#include "ComputeShader.h"
#include "IndexBuffer.h"
//#include "Renderer.h"
#include "VertexArray.h"
#include "VertexBuffer.h"
#include "VertexBufferLayout.h"
//#include "Texture.h"
#include "SSBO.h"


//class GLAudioWindow
//{
//public:
//
//    GLAudioWindow(GLFWwindow* wndptr)
//        : vb(positions, sizeof(positions))
//        , ib(indices, sizeof(indices) / sizeof(*indices))
//        //Serve una funzione dedicata per compilare le shader
//        , screenShader("../../Source/shaders/Vertex.vert", "../../Source/shaders/Fragment.frag")
//        , audioBufferSSBO(2 * 512)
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
//        audioBufferSSBO.bind(2);
//        audioPtr = glMapBuffer(GL_SHADER_STORAGE_BUFFER, GL_READ_WRITE); //Funziona perchè audioBufferSSBO è già bindato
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
//    SSBO<float> audioBufferSSBO;
//    
//    Renderer renderer;
//
//    clock_t start, next_time;
//
//    int W, H;
//};

#define GPU_BUFFER_SIZE (512)
#define GPU_BUFFER_SIZE_BYTES (sizeof(float) * GPU_BUFFER_SIZE)
class AudioRenderer
    : public OpenGLRenderer
{

public:
    AudioRenderer()
    {
        tempBuffer.setSize(2, GPU_BUFFER_SIZE);
    }

    ~AudioRenderer()
    {
        tempBuffer.setSize(0, 0);
    }

    void newOpenGLContextCreated() override
    {

        OpenGLContext* context = OpenGLContext::getCurrentContext();

        context->setContinuousRepainting(true);

        screenShader = std::make_unique<OpenGLShaderProgram>(*OpenGLContext::getCurrentContext());

        auto vertex = Program::readShader("../../Source/shaders/Vertex.vert");
        auto fragment = Program::readShader("../../Source/shaders/Fragment.frag");

        screenShader->addVertexShader(vertex);
        screenShader->addFragmentShader(fragment);
        screenShader->link();

        /*va = std::make_unique<VertexArray>();
        vb = std::make_unique<VertexBuffer>(positions, sizeof(positions));

        layout = std::make_unique<VertexBufferLayout>();
        layout->push<float>(2);
        va->addBuffer(*vb, *layout);

        ib = std::make_unique<IndexBuffer>(indices, sizeof(indices) / sizeof(*indices));

        audioBufferSSBO = std::make_unique<SSBO<float>>(2 * GPU_BUFFER_SIZE);*/

        //GLuint vb = 0;
        //glGenBuffers(1, &vb);
        //glBindBuffer(GL_ARRAY_BUFFER, vb);
        //glBufferData(GL_ARRAY_BUFFER, 8 * sizeof(float), positions, GL_STATIC_DRAW);

        //glGenVertexArrays(1, &quadVAO);
        //glGenBuffers(1, &quadVBO);

        //glBindVertexArray(quadVAO);

        //glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
        //glBufferData(
        //    GL_ARRAY_BUFFER,
        //    sizeof(positions),
        //    positions,
        //    GL_STATIC_DRAW
        //);

        //glEnableVertexAttribArray(0);

        //glVertexAttribPointer(
        //    0,              // location
        //    2,              // x, y
        //    GL_FLOAT,
        //    GL_FALSE,
        //    2 * sizeof(float),
        //    nullptr
        //);

        //glBindVertexArray(0);


    }

    void renderOpenGL() override
    {
        using namespace juce::gl;

        if (OpenGLContext::getCurrentContext() == nullptr) { return; }

        clear();

        //Sincronizzazione tra thread audio e thread OpenGL
        int rdCh = readChannel.get();

        auto cmpPtr = OpenGLContext::getCurrentContext()->getTargetComponent();

        //glViewport(0, 0, cmpPtr->getWidth(), cmpPtr->getHeight());

        glClearColor(0.2f, 0.0f, 0.0f, 1.0f);
        
        /*if (rdCh != -1) { 
        
            audioBufferSSBO->bind(2);
            glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, GPU_BUFFER_SIZE_BYTES, (void*)tempBuffer.getReadPointer(rdCh));
        
        }*/

        /*screenShader->use();
        va->bind();
        ib->bind();
        glDrawElements(GL_TRIANGLES, ib->getCount(), GL_UNSIGNED_INT, nullptr);*/

        screenShader->use();

        /*glBindVertexArray(quadVAO);

        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

        glBindVertexArray(0);*/

        glBegin(GL_POLYGON);
        glVertex2f(-1.0f, -1.0f);
        glVertex2f(-1.0f, 1.0f);
        glVertex2f(1.0f, 1.0f);
        glVertex2f(1.0f, -1.0f);
        glEnd();


    }

    void openGLContextClosing() override
    {
        va.reset();
        ib.reset();
        vb.reset();
        layout.reset();
        screenShader.reset();
        audioBufferSSBO.reset();
    }

    void copyAudioBufferToGPUMemory(const AudioBuffer<float>& buffer)
    {
        auto bufferData = buffer.getArrayOfReadPointers();
        auto numSamples = buffer.getNumSamples();
        
        //PER ORA è SOLO MONO!!!!

        //!!!MANCA LA GESTIONE DELLA BUFFERSIZE CHE DEVE RIENTRARE NEI 512 CAMPIONI DELLA GPU
        
        int wrCh = writeChannel.get();

        jassert(wrCh == 0 || wrCh == 1);
        
        tempBuffer.copyFrom(wrCh, 0, bufferData[0], jmin(numSamples, GPU_BUFFER_SIZE));

        readChannel.set(wrCh);

        writeChannel.set(1 - wrCh);
    }

private:
    float positions[8] = {
        -1.0f,  -1.0f,
        1.0f,   -1.0f,
        1.0f,   1.0f,
        -1.0f,  1.0f,
    };
        
    unsigned int indices[6] = {
        
        0,  1,  2,
        0,  2,  3
    };

    void clear()
    {
        gl::glClear(GL_COLOR_BUFFER_BIT);
    }

        GLuint quadVAO = 0;
    std::unique_ptr<OpenGLShaderProgram> screenShader;
    std::unique_ptr<VertexBuffer> vb;
    std::unique_ptr<IndexBuffer> ib;
    std::unique_ptr<VertexArray> va;
    std::unique_ptr<VertexBufferLayout> layout;

    std::unique_ptr<SSBO<float>> audioBufferSSBO;

    AudioBuffer<float> tempBuffer;
    Atomic<int> writeChannel = 0;
    Atomic<int> readChannel = -1;
};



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