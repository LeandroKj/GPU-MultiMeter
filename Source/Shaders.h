#pragma once

#include <JuceHeader.h>

#include <string>
#include <unordered_map>

class ComputeShaderProgram
{
	friend class DSPManager;

public:
	ComputeShaderProgram();
	~ComputeShaderProgram();

	bool createFromFilepath(const std::string& filepath);

	static std::string readShader(const std::string& filepath);
	static unsigned int compileShader(unsigned int type, const std::string& source);
private:
	bool link();

	bool ok() const;
	void bind() const;
	void unbind() const;

	int getUniformLocation(const std::string& name);
	void printUniforms();

	unsigned int m_RendererID;
	std::unordered_map<std::string, int> m_UniformLocationCache;
};