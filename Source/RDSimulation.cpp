#include "RDSimulation.h"

RDSimulator::RDSimulator(GPUMemory& mem)
	: memoryManager(mem)
{}

bool RDSimulator::initialize(unsigned int w, unsigned int h)
{
	gridUpdater = std::make_unique<ComputeShaderProgram>();

	memoryManager.addSSBO(w * h, SSBOType::grid);

	generateGrid(w, h);

	return memoryManager.ok() && gridUpdater->createFromFilepath("../../Source/shaders/GridUpdater.comp");
}

void RDSimulator::updateGrid()
{
	gridUpdater->bind();
	gridUpdater->dispatchComputation(1,1,1);
}

void RDSimulator::releaseResources()
{
	gridUpdater.reset();
}

void RDSimulator::generateGrid(unsigned int w, unsigned int h)
{
	std::vector<float> data; data.reserve(w * h);

	for (int i = 0; i < (w * h); i++)
	{
		data.push_back((float) i / (float) (w*h));
	}

	if (memoryManager.bindSSBO(SSBOType::grid))
	{
		gl::glBufferSubData(gl::GL_SHADER_STORAGE_BUFFER, 0, sizeof(float) * w * h, data.data());
	}

	gl::glFinish();
}
