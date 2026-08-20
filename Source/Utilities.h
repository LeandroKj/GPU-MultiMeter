#pragma once

//#include <GL/glew.h>
#include <JuceHeader.h>

#include <iostream>

#ifndef FILENAME 
#define FILENAME ([]{ \
  constexpr auto ret {std::string_view(__FILE__).substr(std::string_view(__FILE__).find_last_of("/\\") + 1).data()};         \
  return ret;           \
}())
#endif

#ifndef ASSERT(x)
#define ASSERT(x) if (!(x)) __debugbreak();
#endif

#ifndef GLCall(x)
#define GLCall(x)   GLClearErrors();\
                    x;\
                    ASSERT(GLLogCall(#x, FILENAME, __LINE__))
#endif

void GLClearErrors();

bool GLLogCall(const char* function, const char* file, int line);