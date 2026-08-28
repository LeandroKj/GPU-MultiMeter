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
	memoryBuffer.setSize(2, samplesPerBlock);

}

void SyncBuffer::releaseResources()
{
	syncBuffer.setSize(0, 0);
	memoryBuffer.setSize(0, 0);
}

void SyncBuffer::copyAudio(const AudioBuffer<float>&buffer)
{
    auto bufferData = buffer.getArrayOfReadPointers();
    auto numSamples = buffer.getNumSamples();

    //PER ORA è SOLO MONO!!!!

    //!!!MANCA LA GESTIONE DELLA BUFFERSIZE CHE DEVE RIENTRARE NEI 512 CAMPIONI DELLA GPU

    int wrCh = writeChannel.get();

    jassert(wrCh == 0 || wrCh == 1);

    if (numSamples < GPU_BUFFER_SIZE) { syncBuffer.clear(wrCh, numSamples, GPU_BUFFER_SIZE - numSamples); }
    syncBuffer.copyFrom(wrCh, 0, bufferData[0], jmin(numSamples, GPU_BUFFER_SIZE));

    readChannel.set(wrCh);

    writeChannel.set(1 - wrCh);

    wFrameCount++;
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

    return info;
}
