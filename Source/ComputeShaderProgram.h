#pragma once

#include <JuceHeader.h>

#include <unordered_map>

class ComputeShaderProgram
{
public:
	ComputeShaderProgram(const std::string& source);
	~ComputeShaderProgram();

	static void dispatchComputation(const unsigned int xGroupsize, const unsigned int yGroupsize, const unsigned int zGroupsize);

	static unsigned int compileShader(unsigned int type, const std::string& source);

	void bind() const;
	void unbind() const;

	void setUniform1f(const std::string& name, float f0);
	void setUniform1ui(const std::string& name, unsigned int i0);

private:
	bool link() const;
	int getUniformLocation(const std::string& name);

	unsigned int m_RendererID;
	std::unordered_map<std::string, int> m_UniformLocationCache;
};