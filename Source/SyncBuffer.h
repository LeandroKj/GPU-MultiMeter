#pragma once

struct SyncInfo
{
	void* chPtr[2] = { nullptr, nullptr };
	int rdCh = -1;
	unsigned int numSamples = 0;
	unsigned int wCount = 0;
	unsigned int rCount = 0;
};

class SyncBuffer
{
public:

	SyncBuffer() = default;

	void prepareToPlay(int samplesPerBlock);

	void copyAudio(const AudioBuffer<float>& buffer);

	void releaseResources();

	SyncInfo getNextBuffer();

private:

	void publishBuffer(int channel);

	AudioBuffer<float> syncBuffer[2];
	AudioBuffer<float> memoryBuffer;
	Atomic<int> writeChannel = 0;
	Atomic<int> readChannel = -1;
	Atomic<int> lastReadChannel = -1;

	unsigned int writeHead = 0;
	unsigned int memoryLeftover = 0;
	unsigned int memorySize = 0;

	unsigned int wFrameCount = 0;
	unsigned int rFrameCount = 0;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SyncBuffer);
};