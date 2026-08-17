#pragma once

class VertexBuffer
{
private:

	unsigned int m_RendererID;

public:
	VertexBuffer(const void* data, unsigned int size);
	~VertexBuffer();

	unsigned int count();

	void bind() const;
	void unbind() const;
};

