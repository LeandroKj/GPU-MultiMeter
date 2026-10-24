#include "ComputeShaderProgram.h"
#include "ShaderPreprocessor.h"

#include <iostream>
#include <fstream>
#include <sstream>

using namespace juce::gl;

ComputeShaderProgram::ComputeShaderProgram()
{
    unsigned int program = glCreateProgram();
    m_RendererID = program;
}

ComputeShaderProgram::~ComputeShaderProgram()
{
    glDeleteProgram(m_RendererID);
}

void ComputeShaderProgram::bind() const
{
    if(m_RendererID != 0)
    {
        glUseProgram(m_RendererID);
    }
}

void ComputeShaderProgram::unbind() const
{
    glUseProgram(0);
}

void ComputeShaderProgram::setUniform1f(const std::string& name, float f0)
{
    gl::glUniform1f(getUniformLocation(name), f0);
}

void ComputeShaderProgram::setUniform1ui(const std::string& name, unsigned int i0)
{
    gl::glUniform1ui(getUniformLocation(name), i0);
}

unsigned int ComputeShaderProgram::compileShader(unsigned int type, const std::string& source)
{
    unsigned int id = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(id, 1, &src, nullptr);
    glCompileShader(id);

    int result = 0;
    glGetShaderiv(id, GL_COMPILE_STATUS, &result);
    return ( result == GL_TRUE ? id : 0);
}

int ComputeShaderProgram::getUniformLocation(const std::string & name)
{
    if (m_UniformLocationCache.find(name) != m_UniformLocationCache.end())
        return m_UniformLocationCache[name];
    int location = glGetUniformLocation(m_RendererID, name.c_str());
    if (location == -1)
        DBG("[GL warning] Uniform " << name << " doesn't exist.\n");
    
    m_UniformLocationCache[name] = location;
    return location;
}


bool ComputeShaderProgram::createFromFilepath(const std::string& filepath)
{
    std::string cmpsrc = ShaderPreprocessor::parseShader(filepath);
    unsigned int cs = ComputeShaderProgram::compileShader(GL_COMPUTE_SHADER, cmpsrc);

    if (!cs) { return false; }

    glAttachShader(m_RendererID, cs);
    return link();
}

void ComputeShaderProgram::dispatchComputation(const unsigned int xGroupsize, const unsigned int yGroupsize, const unsigned int zGroupsize)
{
    gl::glDispatchCompute(xGroupsize, yGroupsize, zGroupsize);
    gl::glMemoryBarrier(gl::GL_ALL_BARRIER_BITS);
}

bool ComputeShaderProgram::link() const
{
    bool ok = glIsProgram(m_RendererID);
    glLinkProgram(m_RendererID);
    glValidateProgram(m_RendererID);
    int res;
    glGetProgramiv(m_RendererID, GL_LINK_STATUS, &res);
    ok = ok && (res == GL_TRUE);
    glGetProgramiv(m_RendererID, GL_VALIDATE_STATUS, &res);
    ok = ok && (res == GL_TRUE);
    return ok;

}