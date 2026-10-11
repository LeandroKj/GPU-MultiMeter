#include <JuceHeader.h>

#include "SyncBuffer.h"
#include "Utilities.h"

SyncBuffer::SyncBuffer()
{
    syncBuffer[0].clear();
    syncBuffer[1].clear();
}

void SyncBuffer::prepareToPlay(int samplesPerBlock)
{
	syncBuffer[0].setSize(2, GPU_BUFFER_SIZE);
	syncBuffer[1].setSize(2, GPU_BUFFER_SIZE);
	memoryBuffer.setSize(2, samplesPerBlock);
    memorySize = samplesPerBlock;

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

    if (leftoverSamples > 0)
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

SyncInfo SyncBuffer::getNextBuffer()
{
    SyncInfo info = SyncInfo();

    if (lastReadBufferIndex.get() != readBufferIndex.get())
    {
        auto data = syncBuffer[readBufferIndex.get()].getArrayOfReadPointers();
        info.chPtr[0] = (void*)data[0];
        info.chPtr[1] = (void*)data[1];
        info.rdBuf = readBufferIndex.get();
    }

    lastReadBufferIndex.set(readBufferIndex.get());
    rFrameCount++;

    info.wCount = wFrameCount;
    info.rCount = rFrameCount;

    return info;
}

void SyncBuffer::publishBuffer(int channel)
{
    readBufferIndex.set(channel);

    writeBufferIndex.set(1 - channel);

    wFrameCount++;

    sendChangeMessage();
}
