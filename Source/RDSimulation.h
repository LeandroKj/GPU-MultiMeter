#pragma once

#include <JuceHeader.h>

#include "GPUMemory.h"
#include "ComputeShaderProgram.h"

class RDSimulator
{
public:
	RDSimulator(GPUMemory& mem);

	bool initialize(unsigned int w, unsigned int h);

	void updateGrid();

	void releaseResources();

private:

	bool generateGrid(unsigned int w, unsigned int h);

	bool pingpong = false;

	GPUMemory& memoryManager;
	std::unique_ptr<ComputeShaderProgram> gridUpdater;
	std::unique_ptr<ComputeShaderProgram> gridInitializer;

	unsigned int gridTex;
};