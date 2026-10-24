#include "GPUMemory.h"

using namespace juce::gl;

bool GPUMemory::addSSBO(const unsigned int numberOfUnits, unsigned int format, SSBOName name)
{
    unsigned int unitSizeInBytes = sizeof(float);

    if ((format & SSBOFormat::stereo) != 0) { unitSizeInBytes *= 2; }
    if ((format & SSBOFormat::doubles) != 0) { unitSizeInBytes *= 2; }
    if ((format & SSBOFormat::complex) != 0) { unitSizeInBytes *= 2; }
    if ((format & SSBOFormat::gpubuffer) != 0) { unitSizeInBytes *= GPU_BUFFER_SIZE; }

    return addSSBO(unitSizeInBytes * numberOfUnits, name);

}

bool GPUMemory::addSSBO(const unsigned int numBytes, SSBOName name)
{
    if (SSBOs.find(name) != SSBOs.end())
    {
        jassertfalse;
        return false;
    }
    SSBOs[name] = std::make_unique<SSBO>(numBytes, name);
    return true;
}

bool GPUMemory::bindSSBO(SSBOName name)
{
    if (SSBOs.find(name) == SSBOs.end() || SSBOs[name].get() == nullptr) { jassertfalse; return false; }
    SSBOs[name]->bind();
    return true;
}

bool GPUMemory::fillSSBO(SSBOName name, unsigned int offset, unsigned int numBytes, const void* data)
{
    if (!bindSSBO(name) || numBytes > (SSBOs[name]->getSize() - offset) || data == nullptr) { jassertfalse;  return false; }

    glBufferSubData(gl::GL_SHADER_STORAGE_BUFFER, offset, numBytes, data);
    return true;
}

void GPUMemory::releaseResources()
{
    SSBOs.clear();
}

void GPUMemory::rebindSSBOBases() const
{
    for (auto& ssbo : SSBOs)
    {
        ssbo.second->rebindBase();
    }
}

//SSBO=====================================================
GPUMemory::SSBO::SSBO(unsigned int sz, unsigned int slot)
    : m_RendererID(0)
    , size(sz)
    , bufferBase(slot)
{
    glGenBuffers(1, &m_RendererID);
    rebindBase();

    glBufferData(
        GL_SHADER_STORAGE_BUFFER,
        size,
        nullptr,
        GL_DYNAMIC_COPY
    );

}

GPUMemory::SSBO::~SSBO()
{
    glDeleteBuffers(1, &m_RendererID);
}

void GPUMemory::SSBO::bind() const
{
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_RendererID);
}

void GPUMemory::SSBO::rebindBase() const
{
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, bufferBase, m_RendererID);
}

void GPUMemory::SSBO::unbind() const
{
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}
