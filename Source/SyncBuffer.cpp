#include "SyncBuffer.h"

SyncBuffer::SyncBuffer()
    : glFunction([](const float* const*){})
{
    syncBuffer[0].clear();
    syncBuffer[1].clear();
}

void SyncBuffer::prepareToPlay(unsigned int gpubuffersize, int samplesPerBlock, double sr)
{
    const ScopedLock lock(syncBufferLock);

    sampleRate = sr;

    gpuBlockSize = gpubuffersize;

	syncBuffer[0].setSize(2, gpuBlockSize);
	syncBuffer[1].setSize(2, gpuBlockSize);
	memoryBuffer.setSize(2, samplesPerBlock);

    sendActionMessage("samplerate");

    active = true;
}

void SyncBuffer::releaseResources()
{
    const ScopedLock lock(syncBufferLock);

    active = false;

	syncBuffer[0].setSize(0, 0);
	syncBuffer[1].setSize(0, 0);
	memoryBuffer.setSize(0, 0);
}

void SyncBuffer::setGlFunction(std::function<void(const float* const*)> func)
{
    const ScopedLock lock(syncBufferLock);

    glFunction = func;
}

void SyncBuffer::copyAudio(const AudioBuffer<float>&buffer)
{
    if (!active) { return; }

    auto bufferData = buffer.getArrayOfReadPointers();
    auto numSamples = buffer.getNumSamples();

    //ATTENZIONE! FUNZIONA SOLO SE numSamples < 2 * GPU_BUFFER_SIZE

    jassert(writeBufferIndex == 0 || writeBufferIndex == 1);

    int availableSamples = int(gpuBlockSize - writeHead);
    int leftoverSamples = numSamples - availableSamples;

    for (int stereoChannel = 0; stereoChannel < 2; stereoChannel++)
    {
        syncBuffer[writeBufferIndex].copyFrom(stereoChannel, 0, memoryBuffer.getReadPointer(stereoChannel), jmin(memoryLeftover, gpuBlockSize));
        syncBuffer[writeBufferIndex].copyFrom(stereoChannel, writeHead, bufferData[stereoChannel], jmin(numSamples, availableSamples));
    }
    
    writeHead += numSamples;
    writeHead %= gpuBlockSize;

    if (leftoverSamples >= 0)
    {
        memoryBuffer.clear();
        for (int stereoChannel = 0; stereoChannel < 2; stereoChannel++)
        {
            memoryBuffer.copyFrom(stereoChannel, 0, buffer, stereoChannel, availableSamples, leftoverSamples);
        }
        memoryLeftover = leftoverSamples;
        publishBuffer(writeBufferIndex);

    }

}

const float* const* SyncBuffer::getNextBuffer()
{
    if (!active) { return nullptr; }

    rFrameCount++;

    if (lastReadBufferIndex != readBufferIndex)
    {
        if (const float* const* audio = syncBuffer[readBufferIndex].getArrayOfReadPointers();
            audio && audio[0] && audio[1]
            )
        {
            lastReadBufferIndex = readBufferIndex;
            return audio;
        }

    }

    /*info.wCount = wFrameCount;
    info.rCount = rFrameCount;*/

    return nullptr;
}

void SyncBuffer::initGL(OpenGLContext& ctx)
{
    const ScopedLock lock(syncBufferLock);

    context = &ctx;

    {
        MessageManagerLock lock;
        addChangeListener(this);
    }

}

void SyncBuffer::stopGL()
{
    const ScopedLock lock(syncBufferLock);

    context = nullptr;

    {
        MessageManagerLock lock;
        removeChangeListener(this);
    }
}

double SyncBuffer::getSampleRate()
{
    return sampleRate;
}

void SyncBuffer::changeListenerCallback(ChangeBroadcaster* source) {

    if (source == this)
    {
        if (context) {

            context->executeOnGLThread([this](OpenGLContext& ctx) {

                const ScopedLock lock(syncBufferLock);

                if (auto ptr = getNextBuffer())
                {
                    glFunction(ptr);
                }

                }, false);

        }
    }
}

void SyncBuffer::publishBuffer(int channel)
{
    const ScopedLock lock(syncBufferLock);

    readBufferIndex = channel;

    writeBufferIndex = 1 - channel;

    wFrameCount++;

    sendChangeMessage();

}
