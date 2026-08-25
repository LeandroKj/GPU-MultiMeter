#pragma once

#include <string>
#include <unordered_map>

#include "glm/glm.hpp"

class ComputeShaderProgram
{

public:
	ComputeShaderProgram();
	~ComputeShaderProgram();



	//Set uniforms
	void setUniform1f(const std::string& name, float f0);
	void setUniform1i(const std::string& name, int i0);
	void setUniform1ui(const std::string& name, unsigned int i0);
	void setUniform2f(const std::string& name, float f0, float f1);
	void setUniform2ui(const std::string& name, unsigned int i0, unsigned int i1);
	void setUniform3ui(const std::string& name, unsigned int i0, unsigned int i1, unsigned int i2);
	void setUniform4ui(const std::string& name, unsigned int i0, unsigned int i1, unsigned int i2, unsigned int i3);
	void setUniform4f(const std::string& name, float f0, float f1, float f2, float f3);
	void setUniformMat4f(const std::string& name, const glm::mat4& matrix);

	static std::string readShader(const std::string& filepath);

	bool addComputeShader(const std::string& filepath);
	void link();
	void compute(unsigned int xGroupsize, unsigned int yGroupsize, unsigned int zGroupsize);

private:
	static unsigned int compileShader(unsigned int type, const std::string& source);

	bool ok() const;
	void bind() const;
	void unbind() const;

	int getUniformLocation(const std::string& name);
	void printUniforms();

	unsigned int m_RendererID;
	std::unordered_map<std::string, int> m_UniformLocationCache;

	std::vector<unsigned int> shaderIDs;
};