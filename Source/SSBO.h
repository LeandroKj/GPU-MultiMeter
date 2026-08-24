#pragma once
#include "Utilities.h"

using namespace juce::gl;

template <typename T>
class SSBO
{
private:
	unsigned int m_RendererID;
	unsigned int size;
public:
	SSBO<T>(unsigned int sz, unsigned int slot);
	~SSBO();

	void bind() const;
	void bindBase(unsigned int slot) const;
	void unbind() const;

	inline unsigned int getSize() const { return size; }
};

//Implementazione
template <typename T>
SSBO<T>::SSBO<T>(unsigned int sz, unsigned int slot)
    : m_RendererID(0), size(sz)
{
    GLCall(glGenBuffers(1, &m_RendererID));
    bind();
    bindBase(slot);

    GLCall(glBufferData(
        GL_SHADER_STORAGE_BUFFER,
        sizeof(T) * size,
        nullptr,
        GL_DYNAMIC_COPY
    ));

}

template <typename T>
SSBO<T>::~SSBO()
{
    GLCall(glDeleteBuffers(1, &m_RendererID));
}

template <typename T>
void SSBO<T>::bind() const
{
    GLCall(glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_RendererID));
}

template <typename T>
void SSBO<T>::bindBase(unsigned int slot) const
{
    GLCall(glBindBufferBase(GL_SHADER_STORAGE_BUFFER, slot, m_RendererID));
    GLCall(glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_RendererID));
}

template <typename T>
void SSBO<T>::unbind() const
{
    GLCall(glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0));
}