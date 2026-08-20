#pragma once

#include "Utilities.h"

using namespace juce::gl;

void GLClearErrors()
{

    if (OpenGLContext::getCurrentContext() != nullptr) 
        while (glGetError() != GL_NO_ERROR);

}

bool GLLogCall(const char* function, const char* file, int line)
{
    while (GLenum error = glGetError())
    {
        const char s[] = ""; sprintf("[OpenGL error] code %d by %s at %s:%d", s, error, function, file, line);
        DBG(s);
        return false;
    }
    return true;
}