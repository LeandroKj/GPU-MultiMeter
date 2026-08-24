#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
MultiMeterAudioProcessor::MultiMeterAudioProcessor()
    : parameters(*this, nullptr, "MultiMeter", Parameters::createrParameterLayout())
{
    Parameters::addListenerToAllParameters(parameters, this);
    syncBuffer.setSize(2, GPU_BUFFER_SIZE);

}

MultiMeterAudioProcessor::~MultiMeterAudioProcessor()
{
    syncBuffer.setSize(0, 0);

}

//==============================================================================
const juce::String MultiMeterAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool MultiMeterAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool MultiMeterAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool MultiMeterAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double MultiMeterAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int MultiMeterAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int MultiMeterAudioProcessor::getCurrentProgram()
{
    return 0;
}

void MultiMeterAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String MultiMeterAudioProcessor::getProgramName (int index)
{
    return {};
}

void MultiMeterAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================
void MultiMeterAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    
}

void MultiMeterAudioProcessor::releaseResources()
{

}

void MultiMeterAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    auto numCh = buffer.getNumChannels();
    auto numSamples = buffer.getNumSamples();

    auto bufferData = buffer.getArrayOfReadPointers();

    //Metering

    copyAudioToSyncBuffer(buffer);

    //Processing
    buffer.clear(); //MUTA L'AUDIO ATTENZIONE

}

//==============================================================================
bool MultiMeterAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* MultiMeterAudioProcessor::createEditor()
{
    return new MultiMeterAudioProcessorEditor(*this, parameters);
}

//==============================================================================
void MultiMeterAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void MultiMeterAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName(parameters.state.getType()))
            parameters.replaceState(juce::ValueTree::fromXml(*xmlState));
}

//===================================================================================

void MultiMeterAudioProcessor::copyAudioToSyncBuffer(const AudioBuffer<float>& buffer)
{
    auto bufferData = buffer.getArrayOfReadPointers();
    auto numSamples = buffer.getNumSamples();

    //PER ORA è SOLO MONO!!!!

    //!!!MANCA LA GESTIONE DELLA BUFFERSIZE CHE DEVE RIENTRARE NEI 512 CAMPIONI DELLA GPU


    int wrCh = writeChannel.get();

    jassert(wrCh == 0 || wrCh == 1);

    //if (numSamples < GPU_BUFFER_SIZE) { syncBuffer.clear(wrCh, numSamples, GPU_BUFFER_SIZE - numSamples); }
    syncBuffer.copyFrom(wrCh, 0, bufferData[0], jmin(numSamples, GPU_BUFFER_SIZE));

    readChannel.set(wrCh);

    writeChannel.set(1 - wrCh);

    wFrameCount++;
}

void MultiMeterAudioProcessor::parameterChanged(const String& paramID, float newValue)
{

}

MultiMeterAudioProcessor::SyncInfo MultiMeterAudioProcessor::getReadChannelSyncInfo()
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

void MultiMeterAudioProcessor::setLastReadChannel(int ch)
{
    if (ch >= -1 && ch <= 1) { lastReadChannel.set(ch); rFrameCount++; }
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MultiMeterAudioProcessor();
}

