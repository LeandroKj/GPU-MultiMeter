#pragma once
#include "Utilities.h"

using namespace juce::gl;

class SSBO
{
private:
	unsigned int m_RendererID;
	unsigned int size;
public:
	SSBO(unsigned int sz, unsigned int slot);
	~SSBO();

	void bind() const;
	void bindBase(unsigned int slot) const;
	void unbind() const;

	inline unsigned int getSize() const { return size; }
};