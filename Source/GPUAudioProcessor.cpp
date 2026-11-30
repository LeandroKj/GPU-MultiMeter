#include "GPUAudioProcessor.h"

#include "ShaderPreprocessor.h"

GPUAudioProcessor::GPUAudioProcessor(SyncBuffer& audioSource, OpenGLContext& ctx)
	: syncbuffer(audioSource)
    , context(ctx)
{}

bool GPUAudioProcessor::prepareToPlay(unsigned int log2ofblocksize, unsigned int numberOfFeatures, unsigned int numberOfStereoBuffers, unsigned int receivedAudioBufferIndex)
{
    bool ok = true;

    syncbuffer.initGL(context);

    gpuBlockSize = 1 << log2ofblocksize;

    if (gpuBlockSize < 128 || (gpuBlockSize & (gpuBlockSize - 1)) != 0) { jassertfalse; return false; }

    incomingAudioBufferIndex = receivedAudioBufferIndex;

    ok = ok && memory.initialize(gpuBlockSize, numberOfFeatures, numberOfStereoBuffers + 1);
    ok = ok && engine.prepareToPlay(log2ofblocksize, numberOfStereoBuffers, numberOfFeatures, numberOfStereoBuffers);

    if (ok)
    {
        updateAlpha();

        {
            MessageManagerLock lk;
            syncbuffer.addActionListener(this);
        }
    }

    return ok;

}

void GPUAudioProcessor::releaseResources()
{
    {
        MessageManagerLock lk;
        syncbuffer.removeActionListener(this);
    }

    memory.releaseResources();

}

void GPUAudioProcessor::setProcessingFunction(std::function<void(Engine&)> function)
{
    unsigned int gpuBlockSizeInBytes = sizeof(float) * gpuBlockSize;
    unsigned int offset = incomingAudioBufferIndex * gpuBlockSizeInBytes;
    syncbuffer.setGlFunction([this, function, gpuBlockSizeInBytes, offset](const float* const* audioData)
        {
            //Servono dei controlli per capire se gli indici superano le capacità degli SSBO
            if (memory.fillSSBO(ShaderPreprocessor::SSBOName::audio, offset, gpuBlockSizeInBytes, audioData[0])
                && memory.fillSSBO(ShaderPreprocessor::SSBOName::audio, offset + gpuBlockSizeInBytes, gpuBlockSizeInBytes, audioData[1]))
            {
                function(engine);
            }
        });
}

void GPUAudioProcessor::setDBNormalizationRange(float floor, float ceiling)
{
    engine.setDBRange(floor, ceiling);
}

void GPUAudioProcessor::setReleaseTime(float rt)
{
    jassert(rt >= 0.0f);
    releaseTime = jmax(0.0f, rt);
    updateAlpha();
}

const GPUMemory& GPUAudioProcessor::getMemory()
{
    return memory;
}

void GPUAudioProcessor::actionListenerCallback(const String & message)
{
    if (message == "samplerate") {

        updateAlpha();
    }
    else if (message == "audioavailable")
    {
        syncbuffer.processNextBuffer();
    }
}

void GPUAudioProcessor::updateAlpha()
{
    float alpha = exp(-1.0f / ((float)(syncbuffer.getSampleRate() / (double)(gpuBlockSize)) * releaseTime));

    context.executeOnGLThread([this, alpha](OpenGLContext&) {
        engine.setSmoothingAlpha(alpha);
        }, false);
}
