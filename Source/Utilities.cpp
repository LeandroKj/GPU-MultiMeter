#pragma once

#include "Utilities.h"
#include "GLFW/glfw3.h"

void GLClearErrors()
{

    if (glfwGetCurrentContext() != nullptr) 
        while (glGetError() != GL_NO_ERROR);

}

bool GLLogCall(const char* function, const char* file, int line)
{
    while (GLenum error = glGetError())
    {
        printf("[OpenGL error] code %d by %s at %s:%d", error, function, file, line);
        return false;
    }
    return true;
}