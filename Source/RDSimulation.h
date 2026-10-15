#pragma once

#include <JuceHeader.h>

#include "SharedContextOpenGLComponent.h"
#include "ComputeShaderProgram.h"

class RDSimulator
{
public:

	bool initialize(unsigned int w, unsigned int h);

	void updateGrid();

	void releaseResources();

private:

	bool generateGrid(unsigned int w, unsigned int h);

	bool pingpong = false;

	std::unique_ptr<ComputeShaderProgram> gridUpdater		= nullptr;
	std::unique_ptr<ComputeShaderProgram> gridInitializer	= nullptr;

	unsigned int gridTex;
};