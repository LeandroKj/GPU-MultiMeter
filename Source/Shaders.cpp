#include "Shaders.h"
#include "Utilities.h"

#include <iostream>
#include <fstream>
#include <string>
#include <sstream>

using namespace juce::gl;

ComputeShaderProgram::ComputeShaderProgram()
{
    GLCall(unsigned int program = glCreateProgram());
    m_RendererID = program;
}

ComputeShaderProgram::~ComputeShaderProgram()
{
    for (auto c : shaderIDs)
    {
        GLCall(glDeleteShader(c));
    }

    GLCall(glDeleteProgram(m_RendererID));
}

bool ComputeShaderProgram::ok() const{
    return m_RendererID != 0;
}
void ComputeShaderProgram::bind() const
{
    if(ok())
    {
        GLCall(glUseProgram(m_RendererID));
    }
}

void ComputeShaderProgram::unbind() const
{
    GLCall(glUseProgram(0));
}

void ComputeShaderProgram::setUniform1f(const std::string& name, float f0)
{
    bind();
    GLCall(glUniform1f(getUniformLocation(name), f0));
}

void ComputeShaderProgram::setUniform1i(const std::string& name, int i0)
{
    bind();
    GLCall(glUniform1i(getUniformLocation(name), i0));
}

void ComputeShaderProgram::setUniform1ui(const std::string& name, unsigned int i0)
{
    bind();
    GLCall(glUniform1ui(getUniformLocation(name), i0));
}

void ComputeShaderProgram::setUniform2f(const std::string& name, float f0, float f1)
{
    bind();
    GLCall(glUniform2f(getUniformLocation(name), f0, f1));
}

void ComputeShaderProgram::setUniform2ui(const std::string& name, unsigned int i0, unsigned int i1)
{
    bind();
    GLCall(glUniform2ui(getUniformLocation(name), i0, i1));
}

void ComputeShaderProgram::setUniform3ui(const std::string& name, unsigned int i0, unsigned int i1, unsigned int i2)
{
    bind();
    GLCall(glUniform3ui(getUniformLocation(name), i0, i1, i2));
}

void ComputeShaderProgram::setUniform4f(const std::string& name, float f0, float f1, float f2, float f3)
{
    bind();
    GLCall(glUniform4f(getUniformLocation(name), f0, f1, f2, f3));
}

void ComputeShaderProgram::setUniform4ui(const std::string& name, unsigned int i0, unsigned int i1, unsigned int i2, unsigned int i3)
{
    bind();
    GLCall(glUniform4ui(getUniformLocation(name), i0, i1, i2, i3));
}

void ComputeShaderProgram::setUniformMat4f(const std::string& name, const glm::mat4& matrix)
{
    bind();
    GLCall(glUniformMatrix4fv(getUniformLocation(name), 1, GL_FALSE, &matrix[0][0]));
}


void ComputeShaderProgram::printUniforms() {

    GLint i;
    GLint count;

    GLint size; // size of the variable
    GLenum type; // type of the variable (float, vec3 or mat4, etc)

    const GLsizei bufSize = 16; // maximum name length
    GLchar name[bufSize]; // variable name in GLSL
    GLsizei length; // name length
    glGetProgramiv(m_RendererID, GL_ACTIVE_UNIFORMS, &count);
    std::cout << "Active Uniforms: " << count <<std::endl;

    char outStr[50];

    for (int i = 0; i < count; i++)
    {
        glGetActiveUniform(m_RendererID, (GLuint)i, bufSize, &length, &size, &type, name);

        std::cout << name << std::endl;
    }

    std::cout << std::endl;

}

unsigned int ComputeShaderProgram::compileShader(unsigned int type, const std::string& source)
{
    GLCall(unsigned int id = glCreateShader(type));
    const char* src = source.c_str();
    GLCall(glShaderSource(id, 1, &src, nullptr));
    GLCall(glCompileShader(id));

    int result;
    GLCall(glGetShaderiv(id, GL_COMPILE_STATUS, &result));
    if (result == GL_FALSE)
    {
        int length;
        GLCall(glGetShaderiv(id, GL_INFO_LOG_LENGTH, &length));
        char* message = (char*)alloca(length * sizeof(char));
        GLCall(glGetShaderInfoLog(id, length, &length, message));
        std::cout << "Compilazione della "
            << (type == GL_VERTEX_SHADER ? "vertex" : "fragment")
            << " shader fallita: " << std::endl;
        std::cout << message << std::endl;
        GLCall(glDeleteShader(id));
        return 0;
    }


    return id;
}

std::string ComputeShaderProgram::readShader(const std::string& filepath)
{
    std::ifstream stream(filepath);

    std::string line;
    std::stringstream ss;
    while (std::getline(stream, line))
    {

        ss << line << "\n";
    }

    return ss.str();
}

int ComputeShaderProgram::getUniformLocation(const std::string & name)
{
    if (m_UniformLocationCache.find(name) != m_UniformLocationCache.end())
        return m_UniformLocationCache[name];
    GLCall(int location = glGetUniformLocation(m_RendererID, name.c_str()));
    if (location == -1)
        std::cout << "[GL warning] Uniform " << name << " doesn't exist.\n";
    
    m_UniformLocationCache[name] = location;
    return location;
}




bool ComputeShaderProgram::addComputeShader(const std::string& filepath)
{
    std::string cmpsrc = ComputeShaderProgram::readShader(filepath);
    unsigned int cs = ComputeShaderProgram::compileShader(GL_COMPUTE_SHADER, cmpsrc);

    if (!cs) { return false; }

    GLCall(glAttachShader(m_RendererID, cs));
    shaderIDs.push_back(cs);

    return true;
}

void ComputeShaderProgram::link()
{
    bool ok = glIsProgram(m_RendererID);
    const char* version = (const char*)juce::gl::glGetString(juce::gl::GL_VERSION);
    DBG(version);
    auto ptr = OpenGLContext::getCurrentContext();
    auto ok2 = ptr->isActive();
    GLCall(glLinkProgram(m_RendererID));
    GLCall(glValidateProgram(m_RendererID));

}

void ComputeShaderProgram::compute(unsigned int xGroupsize, unsigned int yGroupsize, unsigned int zGroupsize)
{
    bind();
    GLCall(glDispatchCompute(xGroupsize, yGroupsize, zGroupsize));
    GLCall(glMemoryBarrier(GL_ALL_BARRIER_BITS));
}

//ScreenShader::ScreenShader(const std::string& vertpath, const std::string& fragpath)
//    : ComputeShaderProgram()
//{
//    m_RendererID = createScreenShaderProgram(vertpath, fragpath);
//    printUniforms();
//}
// 
//unsigned int ComputeShaderProgram::createScreenShaderProgram(const std::string& vertpath, const std::string& fragpath)
//{
//    GLCall(unsigned int program = glCreateProgram());
//    std::string vssrc = ComputeShaderProgram::readShader(vertpath);
//    std::string fssrc = ComputeShaderProgram::readShader(fragpath);
//    unsigned int vs = compileShader(GL_VERTEX_SHADER, vssrc);
//    unsigned int fs = compileShader(GL_FRAGMENT_SHADER, fssrc);
//
//    if (fs * vs == 0) {
//        return 0;
//    }
//
//    GLCall(glAttachShader(program, vs));
//    GLCall(glAttachShader(program, fs));
//    GLCall(glLinkProgram(program));
//    GLCall(glValidateProgram(program));
//
//    int result;
//    GLCall(glGetProgramiv(program, GL_VALIDATE_STATUS, &result));
//    if (result == GL_FALSE)
//    {
//        int length;
//        GLCall(glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length));
//        char* message = (char*)alloca(length * sizeof(char));
//        GLCall(glGetProgramInfoLog(program, length, &length, message));
//        std::cout << "Validazione della screen shader con sorgenti "
//            << vertpath << " e " << fragpath
//            << " fallita: " << std::endl;
//        std::cout << message << std::endl;
//        GLCall(glDeleteProgram(program));
//        return 0;
//    }
//
//    GLCall(glDeleteShader(vs));
//    GLCall(glDeleteShader(fs));
//
//    return program;
//
//}