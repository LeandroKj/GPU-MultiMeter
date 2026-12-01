#pragma once

#include <JuceHeader.h>

class SyncBuffer
	: public ActionBroadcaster
	, private ChangeBroadcaster
	, private ChangeListener
{
public:

	SyncBuffer();

	void prepareToPlay(unsigned int gpubuffersize, int samplesPerBlock, double sr);
	void copyAudio(const AudioBuffer<float>& buffer);
	void releaseResources();

	void initGL(OpenGLContext& ctx);
	void setGlFunction(std::function<void(const float* const*)> func);
	void stopGL();

	double getSampleRate();

private:

	void changeListenerCallback(ChangeBroadcaster* source) override;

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
	unsigned int gpuBlockSize = 1;

	OpenGLContext* context = nullptr;
	std::function<void(const float* const*)> glFunction;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SyncBuffer);
};