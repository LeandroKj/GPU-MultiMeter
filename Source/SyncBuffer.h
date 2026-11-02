#pragma once

struct SyncInfo
{
	void* chPtr[2] = { nullptr, nullptr };
	int rdBuf = -1;
	unsigned int wCount = 0;
	unsigned int rCount = 0;
};

class SyncBuffer
	: public ActionBroadcaster
{
public:

	SyncBuffer();

	void prepareToPlay(int samplesPerBlock, double sr);

	void copyAudio(const AudioBuffer<float>& buffer);

	void releaseResources();

	const float* const* getNextBuffer();

	double getSampleRate();

private:

	void publishBuffer(int channel);

	AudioBuffer<float> syncBuffer[2];
	AudioBuffer<float> memoryBuffer;
	Atomic<int> writeBufferIndex = 0;
	Atomic<int> readBufferIndex = -1;
	Atomic<int> lastReadBufferIndex = -1;

	unsigned int writeHead = 0;
	unsigned int memoryLeftover = 0;
	unsigned int memorySize = 0;

	unsigned int wFrameCount = 0;
	unsigned int rFrameCount = 0;

	double sampleRate = 44100.0;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SyncBuffer);
};