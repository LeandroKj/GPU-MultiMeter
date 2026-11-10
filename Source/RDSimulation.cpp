#include "RDSimulation.h"

#include "Utilities.h"
#include "ShaderPreprocessor.h"
#include "ComputeShadersSource.h"

bool RDSimulator::initialize(unsigned int w, unsigned int h)
{
	try
	{
		gridUpdater = std::make_unique<ComputeShaderProgram>(ShaderPreprocessor::parseShader(ComputeSource::GridUpdater));
		gridUpdater->bind();
		gridUpdater->setUniform1ui("u_MagnitudesBufferIndex", 4);
		gridUpdater->setUniform1ui("u_CorrAndSigmaBufferIndex", 2);

		gridInitializer = std::make_unique<ComputeShaderProgram>(ShaderPreprocessor::parseShader(ComputeSource::GridInitializer));
		generateGrid(w, h);
	}
	catch (...)
	{
		return false;
	}

	return true;
}

void RDSimulator::updateGrid()
{
	if (gridUpdater == nullptr) { return; }

	gridUpdater->bind();

	for (int i = 0; i < 10; i++)
	{
		gridUpdater->setUniform1ui("u_PingPong", pingpong);
		gridUpdater->dispatchComputation(GRID_WIDTH / GPU_WARP, GRID_HEIGHT,1);
		pingpong = !pingpong;
	}

}

void RDSimulator::releaseResources()
{
	gridUpdater.reset();
	gridInitializer.reset();
	gl::glDeleteTextures(1, &gridTex);
}

void RDSimulator::generateGrid(unsigned int w, unsigned int h)
{
	using namespace juce::gl;

	//Serve una funzione di memoryManager per fare sta roba
	glCreateTextures(GL_TEXTURE_3D, 1, & gridTex);
	glTextureStorage3D(gridTex, 1, GL_RG32F, w, h, 2);
	glTextureParameteri(gridTex, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTextureParameteri(gridTex, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTextureParameteri(gridTex, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTextureParameteri(gridTex, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glBindImageTexture(0, gridTex, 0, GL_TRUE, 0, GL_READ_WRITE, GL_RG32F);
	glBindTextureUnit(0, gridTex);

	gridInitializer->bind();
	ComputeShaderProgram::dispatchComputation(GRID_WIDTH / GPU_WARP, GRID_HEIGHT,1);

}
