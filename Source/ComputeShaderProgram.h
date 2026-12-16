#pragma once

#include <JuceHeader.h>

class ComputeShaderProgram
{
public:
	ComputeShaderProgram(const std::string& source);
	~ComputeShaderProgram();

	static void dispatchComputation(const unsigned int xGroupsize, const unsigned int yGroupsize, const unsigned int zGroupsize);

	static unsigned int compileShader(unsigned int type, const std::string& source);

	void bind() const;
	void unbind() const;

	void setUniform1f(const String& name, float f0);
	void setUniform1ui(const String& name, unsigned int i0);

private:
	bool link() const;
	int getUniformLocation(const String& name);

	unsigned int m_RendererID;
	std::unordered_map<String, int> m_UniformLocationCache;
	
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ComputeShaderProgram);
};