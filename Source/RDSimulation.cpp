#include "RDSimulation.h"

RDSimulator::RDSimulator(GPUMemory& mem)
	: memoryManager(mem)
{}

bool RDSimulator::initialize(unsigned int w, unsigned int h)
{
	gridUpdater = std::make_unique<ComputeShaderProgram>();

	//Sono due float per cella, per due griglie (ping-pong)
	gridBufferSizeInFloats = 2 * 2 * w * h;
	memoryManager.addSSBO(gridBufferSizeInFloats, SSBOType::grid);

	bool ok = memoryManager.ok();

	generateGrid(w, h);

	if (gridUpdater->createFromFilepath("../../Source/shaders/GridUpdater.comp"))
	{
		gridUpdater->bind();
		gridUpdater->setUniform1f("u_k", k);
		gridUpdater->setUniform1f("u_f", f);
	}
	else {
		ok = false;
	}

	return ok;
}

void RDSimulator::updateGrid()
{
	if (gridUpdater == nullptr) { return; }

	//String s = pingpong ? "ping" : "pong";

	//DBG(s);

	gridUpdater->bind();
	gridUpdater->setUniform1ui("u_PingPong", pingpong);
	gridUpdater->dispatchComputation(1,1,1);

	pingpong = !pingpong;
}

void RDSimulator::releaseResources()
{
	gridUpdater.reset();
}

void RDSimulator::generateGrid(unsigned int w, unsigned int h)
{
	std::vector<float> data; data.resize(gridBufferSizeInFloats);

	for (int i = 0; i < 5 + 0 *gridBufferSizeInFloats / 2; i++)
	{
		data[i] = i % 2;
	}

	if (memoryManager.bindSSBO(SSBOType::grid))
	{
		gl::glBufferSubData(gl::GL_SHADER_STORAGE_BUFFER, 0, sizeof(float) * gridBufferSizeInFloats, data.data());
	}

	gl::glFinish();
}
