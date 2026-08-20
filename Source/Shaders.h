#pragma once

#include <string>
#include <unordered_map>

#include "glm/glm.hpp"

class Program
{

protected:
	unsigned int m_RendererID;
	std::unordered_map<std::string, int> m_UniformLocationCache;

	Program(const unsigned int& id);
	~Program();

	int getUniformLocation(const std::string& name);

	static unsigned int createScreenShaderProgram(const std::string& vertpath, const std::string& fragpath);
	static unsigned int createComputeShaderProgram(const std::vector<std::string>& filepaths);

private:
	static unsigned int compileShader(unsigned int type, const std::string& source);


public:

	static std::string readShader(const std::string& filepath);
	void printUniforms();

	void bind() const;
	void unbind() const;

	bool ok();

	//Set uniforms
	void setUniform1f(const std::string& name, float f0);
	void setUniform1i(const std::string& name, int i0);
	void setUniform2f(const std::string& name, float f0, float f1);
	void setUniform2ui(const std::string& name, unsigned int i0, unsigned int i1);
	void setUniform3ui(const std::string& name, unsigned int i0, unsigned int i1, unsigned int i2);
	void setUniform4ui(const std::string& name, unsigned int i0, unsigned int i1, unsigned int i2, unsigned int i3);
	void setUniform4f(const std::string& name, float f0, float f1, float f2, float f3);
	void setUniformMat4f(const std::string& name, const glm::mat4& matrix);

};

class ComputeShader :
	public Program
{

public:
	ComputeShader(const std::vector<std::string>& filepaths);
	void compute(unsigned int xGroupsize, unsigned int yGroupsize, unsigned int zGroupsize);

};

class ScreenShader
	: public Program
{

public:
	ScreenShader(const std::string& vertpath, const std::string& fragpath);
};

