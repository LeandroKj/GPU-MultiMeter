#include "SSBO.h"

using namespace juce::gl;

SSBO::SSBO(unsigned int sz, unsigned int slot)
    : m_RendererID(0), size(sz)
{
    glGenBuffers(1, &m_RendererID);
    bind();
    bindBase(slot);

    glBufferData(
        GL_SHADER_STORAGE_BUFFER,
        sizeof(float) * size,
        nullptr,
        GL_DYNAMIC_COPY
    );

}

SSBO::~SSBO()
{
    glDeleteBuffers(1, &m_RendererID);
}

void SSBO::bind() const
{
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_RendererID);
}

void SSBO::bindBase(unsigned int slot) const
{
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, slot, m_RendererID);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_RendererID);
}

void SSBO::unbind() const
{
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}