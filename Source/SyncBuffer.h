#pragma once

struct SyncInfo
{
	void* chPtr = nullptr;
	int rdCh = -1;
	unsigned int numSamples = 0;
};

class SyncBuffer
{
public:
	SyncBuffer();
	~SyncBuffer();

	void prepareToPlay(int samplesPerBlock);

	void copyAudio(const AudioBuffer<float>& buffer);

	void releaseResources();

	void setLastReadChannel(int ch);
	SyncInfo getReadChannelSyncInfo();

private:
	AudioBuffer<float> syncBuffer;
	AudioBuffer<float> memoryBuffer;
	Atomic<int> writeChannel = 0;
	Atomic<int> readChannel = -1;
	Atomic<int> lastReadChannel = -1;

	unsigned int writeHeads[2] = {0, 0};
	unsigned int memoryWriteHeads[2] = {0, 0};

	int wFrameCount = 0;
	int rFrameCount = 0;
};