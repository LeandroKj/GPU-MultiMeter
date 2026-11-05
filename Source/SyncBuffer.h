#pragma once

#include "SharedOpenGLContextManager.h"

class SyncBuffer
	: public ActionBroadcaster
{
public:

	SyncBuffer();

	void prepareToPlay(int samplesPerBlock, double sr);

	void copyAudio(const AudioBuffer<float>& buffer);

	void releaseResources();


	void executeOnNextBuffer(OpenGLContext& contextToExecuteOn, std::function<void(const float* const*)> func);

	double getSampleRate();

private:

	SharedOpenGLContextManager* receiver = nullptr;

	void publishBuffer(int channel);
	const float* const* getNextBuffer();

	AudioBuffer<float> syncBuffer[2];
	AudioBuffer<float> memoryBuffer;
	int writeBufferIndex = 0;
	int readBufferIndex = -1;
	int lastReadBufferIndex = -1;

	unsigned int writeHead = 0;
	unsigned int memoryLeftover = 0;

	bool active = false;

	CriticalSection syncBufferLock;

	unsigned int wFrameCount = 0;
	unsigned int rFrameCount = 0;

	double sampleRate = 44100.0;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SyncBuffer);
};