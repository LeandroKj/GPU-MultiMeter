#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
MultiMeterAudioProcessor::MultiMeterAudioProcessor()
    : parameters(*this, nullptr, "MultiMeter", Parameters::createrParameterLayout())
{
    Parameters::addListenerToAllParameters(parameters, this);

}

MultiMeterAudioProcessor::~MultiMeterAudioProcessor()
{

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
    syncBuffer.prepareToPlay(samplesPerBlock);
}

void MultiMeterAudioProcessor::releaseResources()
{
    syncBuffer.releaseResources();

    rdWindow.deleteAndZero();
}

void MultiMeterAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    //Metering
    syncBuffer.copyAudio(buffer);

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
    return new MultiMeterAudioProcessorEditor(*this);//, glContext);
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

SyncBuffer& MultiMeterAudioProcessor::getSyncBuffer()
{
    return syncBuffer;
}

Component::SafePointer<RDWindow> MultiMeterAudioProcessor::newRDWindow()
{
    //Questa operazione può essere tranquillamente eseguita dal processor perchè viene chiamata dal message thread, non dall'audio thread
    rdWindow.deleteAndZero();
    rdWindow = Component::SafePointer(new RDWindow(syncBuffer));
    return rdWindow;
}

Component::SafePointer<RDWindow> MultiMeterAudioProcessor::getRDWindow()
{
    return rdWindow;
}

//===================================================================================

void MultiMeterAudioProcessor::parameterChanged(const String& paramID, float newValue)
{

}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MultiMeterAudioProcessor();
}

