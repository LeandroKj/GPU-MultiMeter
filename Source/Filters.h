#pragma once

#include <JuceHeader.h>

class SimpleFilter
{
public:

	SimpleFilter(int numCh, dsp::StateVariableFilter::Parameters<float>::Type type, float res = 1.0f / sqrt(2.0f))
	{
		spec.numChannels = numCh;
		filter.state->type = type;
		resonance = res;
	}

	~SimpleFilter()
	{}

	void prepareToPlay(double sampleRate, int samplesPerBlock, float cutoff)
	{
		spec.maximumBlockSize = samplesPerBlock;
		spec.sampleRate = sampleRate;
		cutoffFreq = cutoff;

		filter.reset();
		filter.prepare(spec);
		update();
	}

	void releaseResources()
	{}

	void processBlock(AudioBuffer<float>& buffer)
	{

		dsp::AudioBlock<float> block(buffer);

		filter.process(dsp::ProcessContextReplacing<float>(block));

	}

	void setResonance(float newRes)
	{
		jassert(newRes > 0);
		resonance = newRes;
		update();
	}

	void setFrequencyHz(float newFreq)
	{
		jassert(newFreq > 0);
		cutoffFreq = newFreq;
		update();
	}

private:

	void update()
	{
		filter.state->setCutOffFrequency(spec.sampleRate, cutoffFreq, resonance);
	}

	float cutoffFreq = 1000.0f;
	float resonance = 1.0f / sqrt(2.0f);
	dsp::ProcessSpec spec;

	dsp::ProcessorDuplicator<dsp::StateVariableFilter::Filter<float>, dsp::StateVariableFilter::Parameters<float>> filter;

};