#include "GPUMemory.h"

bool GPUMemory::addSSBO(const unsigned int numberOfUnits, unsigned int format, SSBOName name)
{
    if (SSBOs.find(name) != SSBOs.end())
    {
        initialized = false;
        jassertfalse;
        return false;
    }

    unsigned int unitSizeInBytes = sizeof(float);

    if ((format & SSBOFormat::stereo) != 0) { unitSizeInBytes *= 2; }
    if ((format & SSBOFormat::doubles) != 0) { unitSizeInBytes *= 2; }
    if ((format & SSBOFormat::complex) != 0) { unitSizeInBytes *= 2; }
    if ((format & SSBOFormat::buffer) != 0) { unitSizeInBytes *= GPU_BUFFER_SIZE; }

    SSBOs[name] = std::make_unique<SSBO>(numberOfUnits * unitSizeInBytes, name);

    return true;

}

bool GPUMemory::bindSSBO(SSBOName name)
{
    if (SSBOs.find(name) == SSBOs.end() || SSBOs[name].get() == nullptr) { jassertfalse; return false; }
    SSBOs[name]->bind();
    return true;
}

void GPUMemory::releaseResources()
{
    SSBOs.clear();
}

bool GPUMemory::ok()
{
    return initialized;
}

using namespace juce::gl;

GPUMemory::SSBO::SSBO(unsigned int sz, unsigned int slot)
    : m_RendererID(0), size(sz)
{
    glGenBuffers(1, &m_RendererID);
    bind();
    bindBase(slot);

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

void GPUMemory::SSBO::bindBase(unsigned int slot) const
{
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, slot, m_RendererID);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_RendererID);
}

void GPUMemory::SSBO::unbind() const
{
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}
