#pragma once

#include <JuceHeader.h>

class RMSFollower
{
public:
	RMSFollower(float defaultTime = 0.05f, float defaultMaxTime = 1.0)
		: RMSTime(defaultTime)
		, maxTime(defaultMaxTime)
	{

	}

	~RMSFollower() {}

	void prepareToPlay(double sr)
	{
		sampleRate = sr;
		history.setSize(1, roundToInt(maxTime * sampleRate));
		reset();
	}

	void releaseResources()
	{
		history.setSize(0, 0);
	}

	void processBlock(AudioBuffer<float>& buffer, const int numSamples)
	{
		auto bufferData = buffer.getWritePointer(0); //Perchè sappiamo per design che il sidechain è mono
		auto historyData = history.getWritePointer(0);

		FloatVectorOperations::multiply(bufferData, bufferData, numSamples);
		FloatVectorOperations::multiply(bufferData, 1.0f / static_cast<float>(windowSize), numSamples);

		for (int s = 0; s < numSamples; s++)
		{
			sum += bufferData[s] - historyData[historyIndex];
			historyData[historyIndex] = bufferData[s];
			bufferData[s] = sqrt(sum);
			++historyIndex %= windowSize;
		}
	}

	void setRMSTimeInSec(float newValue)
	{
		RMSTime = newValue;
		reset();
	}

private:
	void reset()
	{
		windowSize = jlimit(1, history.getNumSamples(), roundToInt(RMSTime * sampleRate));

		history.clear();
		historyIndex = 0;
		sum = 0.0f;
	}

	float sum = 0.0f;

	AudioBuffer<float> history;
	int historyIndex = 0;
	float maxTime;

	double sampleRate;
	float RMSTime;
	int windowSize = 1;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RMSFollower)
};

class StereoRMSCalculator
{
public:
	StereoRMSCalculator()
	{

	}

	~StereoRMSCalculator() {}

	void prepareToPlay(double sr)
	{

	}

	void releaseResources()
	{

	}

	void calculate(AudioBuffer<float>& buffer, const int ch, const int numSamples)
	{
		auto numCh = buffer.getNumChannels();

		if (ch >= numCh) { return; }

		auto bufferData = buffer.getWritePointer(ch);
		FloatVectorOperations::multiply(bufferData, bufferData, numSamples);
		FloatVectorOperations::multiply(bufferData, 1.0f / static_cast<float>(numSamples), numSamples);

		float sum = 0.0f;
		for (int s = 0; s < numSamples; s++)
		{
			sum += bufferData[s];
		}

		RMS[ch] = sqrt(sum);

	}

	float getCalculatedValues(const int ch) {
	
		return ch < 2 ? RMS[ch] : 0;
	}

private:

	int numCh;
	float RMS[2];

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StereoRMSCalculator)
};

template <typename T>
class ValueSampler : public Timer
{
public:
	ValueSampler(float fps)
	{
		FPS = fps;
		startTimerHz(FPS);
	}

	~ValueSampler()
	{
		stopTimer();
	}

	virtual void updateValue() = 0;

	void connectTo(Atomic<T>& target)
	{
		observedValue = &target;
	}

	T getValue() {
		if (observedValue == nullptr) return 0.0f;
		auto snap = observedValue->get();
		updateValue();
		return snap;
	}

	void addListener(Component* c)
	{
		if (c != nullptr)
		{
			listeners.push_back(c);
		}
	}

	/*void setFps(float fps)
	{
		jassert(fps > 0);
		FPS = fps;
		startTimerHz(FPS);
	}*/

protected:

	Atomic<T>* observedValue;
	float FPS = 60;

private:

	std::vector<Component*> listeners;

	void timerCallback() override
	{
		//updateValue();
		for (Component* c : listeners)
		{
			c->repaint();
		}
	}

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ValueSampler)
};

class PeakValueSampler : public ValueSampler<float>
{
public:
	PeakValueSampler(float fps, float rt)
		: ValueSampler<float>(fps)
	{
		setReleaseTime(rt);
	}

	~PeakValueSampler()
	{}

	void updateValue() override
	{
		auto snapshot = observedValue->get();
		observedValue->set(snapshot * alpha);
	}

	void setReleaseTime(float rt)
	{
		if (rt > 0.0f) { alpha = exp(-1.0f / (FPS * rt)); }
	}

private:
	float alpha = 0.9;
};