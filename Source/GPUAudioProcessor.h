#pragma once

#include "OpenGLAudioEngine.h"
#include "GPUMemory.h"
#include "SyncBuffer.h"

class GPUAudioProcessor
	: private ActionListener
{
public:

	typedef OpenGLAudioEngine Engine;

	GPUAudioProcessor(SyncBuffer& audioSource, OpenGLContext& contextToUse);

	bool prepareToPlay(	unsigned int log2ofblocksize,
						unsigned int numberOfFeatures,
						unsigned int numberOfStereoBuffers,
						unsigned int receivedAudioBufferIndex);

	void releaseResources();

	void setProcessingFunction(std::function<void(Engine&)> function);

	void setDBNormalizationRange(float floor, float ceiling);
	void setReleaseTime(float rt);

	const GPUMemory& getMemory();

private:

	void actionListenerCallback(const String& message) override;

	void updateAlpha();
	float alpha = 0.99f;
	Atomic<bool> shouldUpdateAlpha = false;

	unsigned int gpuBlockSize = 0;
	unsigned int numAllocatedFeatures = 0;
	unsigned int numAllocatedAudioBuffers = 0;
	unsigned int incomingAudioBufferIndex = 0;

	OpenGLAudioEngine engine;
	GPUMemory memory;

	SyncBuffer& syncbuffer;
	OpenGLContext& context;

	float releaseTime = 0.25f;
	
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GPUAudioProcessor);

};