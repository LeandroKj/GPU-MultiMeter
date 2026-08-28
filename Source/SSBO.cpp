#include "SSBO.h"

SSBO::SSBO(unsigned int sz, unsigned int slot)
    : m_RendererID(0), size(sz)
{
    GLCall(glGenBuffers(1, &m_RendererID));
    bind();
    bindBase(slot);

    GLCall(glBufferData(
        GL_SHADER_STORAGE_BUFFER,
        sizeof(float) * size,
        nullptr,
        GL_DYNAMIC_COPY
    ));

}

SSBO::~SSBO()
{
    GLCall(glDeleteBuffers(1, &m_RendererID));
}

void SSBO::bind() const
{
    GLCall(glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_RendererID));
}

void SSBO::bindBase(unsigned int slot) const
{
    GLCall(glBindBufferBase(GL_SHADER_STORAGE_BUFFER, slot, m_RendererID));
    GLCall(glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_RendererID));
}

void SSBO::unbind() const
{
    GLCall(glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0));
}