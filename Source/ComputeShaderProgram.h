#pragma once

#include <JuceHeader.h>

#include <string>
#include <unordered_map>

class ComputeShaderProgram
{
	friend class GPUAudioProcessor;
	friend class RDSimulator;

public:
	ComputeShaderProgram();
	~ComputeShaderProgram();

	bool createFromFilepath(const std::string& filepath);

	void dispatchComputation(const unsigned int xGroupsize, const unsigned int yGroupsize, const unsigned int zGroupsize);

	static std::string readShader(const std::string& filepath);
	static unsigned int compileShader(unsigned int type, const std::string& source);

private:
	bool link();

	void bind() const;
	void unbind() const;

	int getUniformLocation(const std::string& name);

	unsigned int m_RendererID;
	std::unordered_map<std::string, int> m_UniformLocationCache;
};