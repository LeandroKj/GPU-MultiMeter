#include <JuceHeader.h>

#include "SyncBuffer.h"
#include "Utilities.h"

SyncBuffer::SyncBuffer()
{
    syncBuffer[0].clear();
    syncBuffer[1].clear();
}

void SyncBuffer::prepareToPlay(int samplesPerBlock, double sr)
{
    sampleRate = sr;

	syncBuffer[0].setSize(2, GPU_BUFFER_SIZE);
	syncBuffer[1].setSize(2, GPU_BUFFER_SIZE);
	memoryBuffer.setSize(2, samplesPerBlock);
    memorySize = samplesPerBlock;

    sendActionMessage("samplerate");

}

void SyncBuffer::releaseResources()
{
	syncBuffer[0].setSize(0, 0);
	syncBuffer[1].setSize(0, 0);
	memoryBuffer.setSize(0, 0);
    memorySize = 0;
}

void SyncBuffer::copyAudio(const AudioBuffer<float>&buffer)
{
    if (memorySize <= 0) { return; }

    auto bufferData = buffer.getArrayOfReadPointers();
    auto numSamples = buffer.getNumSamples();

    //ATTENZIONE! FUNZIONA SOLO SE numSamples < 2 * GPU_BUFFER_SIZE

    int wrCh = writeBufferIndex.get();

    jassert(wrCh == 0 || wrCh == 1);

    int availableSamples = int(GPU_BUFFER_SIZE - writeHead);
    int leftoverSamples = numSamples - availableSamples;

    for (int stereoChannel = 0; stereoChannel < 2; stereoChannel++)
    {
        syncBuffer[wrCh].copyFrom(stereoChannel, 0, memoryBuffer.getReadPointer(stereoChannel), jmin(memoryLeftover, GPU_BUFFER_SIZE));
        syncBuffer[wrCh].copyFrom(stereoChannel, writeHead, bufferData[stereoChannel], jmin(numSamples, availableSamples));
    }
    
    writeHead += numSamples;
    writeHead %= GPU_BUFFER_SIZE;

    if (leftoverSamples >= 0)
    {
        memoryBuffer.clear();
        for (int stereoChannel = 0; stereoChannel < 2; stereoChannel++)
        {
            memoryBuffer.copyFrom(stereoChannel, 0, buffer, stereoChannel, availableSamples, leftoverSamples);
        }
        memoryLeftover = leftoverSamples;
        publishBuffer(wrCh);

    }

}

const float* const* SyncBuffer::getNextBuffer()
{
    rFrameCount++;

    if (lastReadBufferIndex.get() != readBufferIndex.get())
    {
        if (const float* const* audio = syncBuffer[readBufferIndex.get()].getArrayOfReadPointers();
            audio && audio[0] && audio[1]
            )
        {
            lastReadBufferIndex.set(readBufferIndex.get());
            return audio;
        }

    }

    /*info.wCount = wFrameCount;
    info.rCount = rFrameCount;*/

    return nullptr;
}

double SyncBuffer::getSampleRate()
{
    return sampleRate;
}

void SyncBuffer::publishBuffer(int channel)
{
    readBufferIndex.set(channel);

    writeBufferIndex.set(1 - channel);

    wFrameCount++;

    sendActionMessage("readbuffer");
}
