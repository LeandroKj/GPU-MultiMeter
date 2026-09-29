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

	void generateGrid(unsigned int w, unsigned int h);

	unsigned int gridBufferSizeInFloats = 0;

	float k = .06264f;
	float f = .06100f;

	bool pingpong = false;

	GPUMemory& memoryManager;
	std::unique_ptr<ComputeShaderProgram> gridUpdater;
};