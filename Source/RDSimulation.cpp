#include "RDSimulation.h"

RDSimulator::RDSimulator(GPUMemory& mem)
	: memoryManager(mem)
{}

bool RDSimulator::initialize(unsigned int w, unsigned int h)
{
	gridUpdater = std::make_unique<ComputeShaderProgram>();
	gridInitializer = std::make_unique<ComputeShaderProgram>();

	//Sono due float per cella, per due griglie (ping-pong)
	memoryManager.addSSBO(2 * 2 * w * h, SSBOType::grid);

	return		memoryManager.ok()
			&&	generateGrid(w, h)
			&&	gridUpdater->createFromFilepath("../../Source/shaders/GridUpdater.comp")
		;
}

void RDSimulator::updateGrid()
{
	if (gridUpdater == nullptr) { return; }

	//String s = pingpong ? "ping" : "pong";

	//DBG(s);

	gridUpdater->bind();

	for (int i = 0; i < 100; i++)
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
	std::vector<float> data; data.resize(2 * 2 * w * h);

	if (!gridInitializer->createFromFilepath("../../Source/shaders/GridInitializer.comp")) { return false; }

	gridInitializer->bind();

	int maxInvocations;
	int maxWorkgroups[3];
	int maxWorkgroupSize[3];

	gl::glGetIntegerv(gl::GL_MAX_COMPUTE_WORK_GROUP_INVOCATIONS, &maxInvocations);

	for (int i = 0; i < 3; i++)
	{
		gl::glGetIntegeri_v(gl::GL_MAX_COMPUTE_WORK_GROUP_COUNT, i, &maxWorkgroups[i]);
		gl::glGetIntegeri_v(gl::GL_MAX_COMPUTE_WORK_GROUP_SIZE, i, &maxWorkgroupSize[i]);

	}

	gridInitializer->dispatchComputation(GRID_WIDTH / GPU_WARP, GRID_HEIGHT,1);
	return true;

}
