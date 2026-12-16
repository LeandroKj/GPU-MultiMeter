#pragma once

#include <JuceHeader.h>

#include "ComputeShaderProgram.h"
#include "PluginParameters.h"

class RDSimulator
	: public AudioProcessorValueTreeState::Listener
{
public:

	RDSimulator(AudioProcessorValueTreeState& apvts);

	bool initialize(unsigned int w, unsigned int h);

	void updateGrid();

	void releaseResources();

private:

	AudioProcessorValueTreeState& valueTree;
	void parameterChanged(const String& paramID, float newValue) override;

	unsigned int getNumIterations(float speed);
	float getDiffRateFromSpeedParameter(float speed);

	struct UpdateJob
	{
		Atomic<bool> shouldUpdate;
		float value;
	};
	std::unordered_map<String, UpdateJob> updateJobs;
	unsigned int numIterations = getNumIterations(Parameters::defaultRDSpeed);

	void generateGrid();

	bool pingpong = false;

	std::unique_ptr<ComputeShaderProgram> gridUpdater		= nullptr;
	std::unique_ptr<ComputeShaderProgram> gridInitializer	= nullptr;

	unsigned int gridTex;
	unsigned int width = 1;
	unsigned int height = 1;
	
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RDSimulator);

};