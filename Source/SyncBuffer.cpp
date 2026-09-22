#include <JuceHeader.h>

#include "SyncBuffer.h"
#include "Renderer.h"

SyncBuffer::SyncBuffer()
{

}

SyncBuffer::~SyncBuffer()
{
    releaseResources();
}

void SyncBuffer::prepareToPlay(int samplesPerBlock)
{
	syncBuffer.setSize(2, GPU_BUFFER_SIZE);
	memoryBuffer.setSize(1, samplesPerBlock);
    memorySize = samplesPerBlock;

}

void SyncBuffer::releaseResources()
{
	syncBuffer.setSize(0, 0);
	memoryBuffer.setSize(0, 0);
    memorySize = 0;
}

void SyncBuffer::copyAudio(const AudioBuffer<float>&buffer)
{
    if (memorySize < 0) { return; }

    auto bufferData = buffer.getArrayOfReadPointers();
    auto numSamples = buffer.getNumSamples();

    //PER ORA è SOLO MONO!!!!

    //PROBLEMA: FUNZIONA SOLO SE numSamples < 2 * GPU_BUFFER_SIZE

    int wrCh = writeChannel.get();

    jassert(wrCh == 0 || wrCh == 1);

    int availableSamples = int(GPU_BUFFER_SIZE - writeHead);
    int leftoverSamples = numSamples - availableSamples;
    
    syncBuffer.copyFrom(wrCh, 0, memoryBuffer.getReadPointer(0), jmin(int(memoryLeftover), int(GPU_BUFFER_SIZE)));

    syncBuffer.copyFrom(wrCh, writeHead, bufferData[0], jmin(numSamples, availableSamples));
    writeHead += numSamples;
    writeHead %= GPU_BUFFER_SIZE;

    if (leftoverSamples > 0)
    {
        memoryBuffer.clear();
        memoryBuffer.copyFrom(0, 0, buffer, 0, availableSamples, leftoverSamples);
        memoryLeftover = leftoverSamples;
        publishBuffer(wrCh);

    }

}


void SyncBuffer::setLastReadChannel(int ch)
{
    if (ch >= -1 && ch <= 1) { lastReadChannel.set(ch); rFrameCount++; }
}

SyncInfo SyncBuffer::getReadChannelSyncInfo()
{
    SyncInfo info = SyncInfo();

    if (lastReadChannel.get() != readChannel.get())
    {
        info.chPtr = (void*)syncBuffer.getReadPointer(readChannel.get());
        info.numSamples = syncBuffer.getNumSamples();
        info.rdCh = readChannel.get();
    }

    info.wCount = wFrameCount;
    info.rCount = rFrameCount;

    return info;
}

void SyncBuffer::publishBuffer(int channel)
{
    readChannel.set(channel);

    writeChannel.set(1 - channel);

    wFrameCount++;
}
