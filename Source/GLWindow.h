#pragma once

#include "Utilities.h"
#include <GLFW/glfw3.h>

#include "Shaders.h"
#include "ComputeShader.h"
#include "IndexBuffer.h"
#include "Renderer.h"
#include "VertexArray.h"
#include "VertexBuffer.h"
#include "VertexBufferLayout.h"
#include "Texture.h"
#include "SSBO.h"

#define W 2000
#define H 1000
#define GRID_W 400
#define GRID_H 200

int openWindow(void)
{
    {
    GLFWwindow* window;

    /* Initialize the library */
    if (!glfwInit())
        return -1;


    /* Create a windowed mode window and its OpenGL context */
    const char* windowName = "Hello World";
    window = glfwCreateWindow(W, H, windowName, NULL, NULL);
    if (!window)
    {
        glfwTerminate();
        return -1;
    }

    /* Make the window's context current */
    glfwMakeContextCurrent(window);

    glfwSwapInterval(0);

    if (glewInit() != GLEW_OK)
    {
        //std::cout << "Errore con Glew!!!";
    }

    std::cout << glGetString(GL_VERSION) << std::endl;
    float positions[] = {
        -1.0f,  -1.0f,
        1.0f,   -1.0f,
        1.0f,   1.0f,
        -1.0f,  1.0f,
    };

    unsigned int indices[] = {

        0,  1,  2,
        0,  2,  3
    };

    GLCall(glEnable(GL_BLEND));
    GLCall(glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA));
    GLCall(glBlendEquation(GL_MAX));

    VertexArray va;
    VertexBuffer vb(positions, sizeof(positions));
    VertexBufferLayout layout;
    layout.push<float>(2);
    va.addBuffer(vb, layout);

    IndexBuffer ib(indices, sizeof(indices) / sizeof(*indices));

    float ratio = float(W) / float(H);

    ScreenShader screenShader("../../Source/shaders/Vertex.vert", "../../Source/shaders/Fragment.frag");
    ComputeShader initShader("../../Source/shaders/initComp.comp");
    ComputeShader updateGridShader("../../Source/shaders/updateGrid.comp");
    ComputeShader calculateGridShader("../../Source/shaders/calculateGrid.comp");

    //Forse sarebbe meglio se la griglia fosse semplicemente una stringa di bit
    SSBO<unsigned int> GOLGrid(GRID_H * GRID_W * 4);
    GOLGrid.bind(0);

    SSBO<unsigned int> GOLGridInfo(3);
    GOLGridInfo.bind(1);

    SSBO<float> TestLink(1);
    TestLink.bind(2);
    void* dataPtr = glMapBuffer(GL_SHADER_STORAGE_BUFFER, GL_READ_WRITE); //Funziona perchè TestLink è già bindato
    assert(dataPtr != nullptr);

    initShader.setUniform3ui("u_GridInfo", GRID_W, GRID_H, GRID_W * GRID_H);
    initShader.setUniform1i("u_Time", clock());
    initShader.compute(GRID_W, GRID_H, 1);


    Texture texture("../../Resources/textures/Fototessera.jpg");

    //Questi due numeri devono coincidere perchè indicano lo slot a cui è legata la texture
    /*texture.bind(0);
    screenShader.setUniform1i("u_Texture", 0);*/

    Renderer renderer;


    /* Loop until the user closes the window */
    bool ok = screenShader.ok() && initShader.ok();
    clock_t start = clock();
    clock_t next_time = start + CLOCKS_PER_SEC;
    if (ok) {
        while (!glfwWindowShouldClose(window))
        {
            /* Render here */
            renderer.clear();


            float secs = float(clock() - start) / CLOCKS_PER_SEC;

            memmove(dataPtr, &secs, sizeof(float));

            if (clock() > next_time) {
                calculateGridShader.compute(GRID_W, GRID_H, 1);
                updateGridShader.compute(GRID_W, GRID_H, 1);
                next_time += 0.0005 * CLOCKS_PER_SEC;
                //std::cout << "Update!\n";
            }

            screenShader.setUniform1f("u_Time", secs);
            screenShader.setUniform2f("u_ScreenSize", W, H);
            screenShader.setUniform2f("u_TextSize", texture.getWidth(), texture.getHeight());
            renderer.draw(va, ib, screenShader);

            /* Swap front and back buffers */
            glfwSwapBuffers(window);

            /* Poll for and process events */
            glfwPollEvents();
        }
    }
    else {
        std::cout << "Qualcosa è andato storto nella compilazione delle shader";
    }

    } // <- Questo scope serve solamente a garantire che i distruttori dei vari oggetti (che chiamano funzioni tipo glDelete[...] vengano chiamati PRIMA che il contesto glfw venga eliminato
    glfwTerminate();
    return 0;
}