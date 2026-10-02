#include "RDSimulation.h"

RDSimulator::RDSimulator(GPUMemory& mem)
	: memoryManager(mem)
{}

bool RDSimulator::initialize(unsigned int w, unsigned int h)
{
	gridUpdater = std::make_unique<ComputeShaderProgram>();
	gridInitializer = std::make_unique<ComputeShaderProgram>();

	return		generateGrid(w, h)
			&&	gridUpdater->createFromFilepath("../../Source/shaders/GridUpdater.comp")
		;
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
}

bool RDSimulator::generateGrid(unsigned int w, unsigned int h)
{
	using namespace juce::gl;

	if (!gridInitializer->createFromFilepath("../../Source/shaders/GridInitializer.comp")) { return false; }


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
	gridInitializer->dispatchComputation(GRID_WIDTH / GPU_WARP, GRID_HEIGHT,1);

	return true;

}
