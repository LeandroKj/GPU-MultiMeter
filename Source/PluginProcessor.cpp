#include "PluginProcessor.h"
#include "PluginEditor.h"

#include "ShaderPreprocessor.h"
#include "FragmentShadersSource.h"

//==============================================================================
MultiMeterAudioProcessor::MultiMeterAudioProcessor()
    : parameters(*this, nullptr, "MultiMeter", Parameters::createrParameterLayout())
{
    ShaderPreprocessor::getInstance()->setLog2ofBufferSize(Parameters::LOG2_GPU_BUFFER_SIZE);
    ShaderPreprocessor::getInstance()->setBaseColor(Parameters::BASECOLOR);
    ShaderPreprocessor::getInstance()->setShaderDirectory(FragmentSource::fragmentShadersDirectory);
}

MultiMeterAudioProcessor::~MultiMeterAudioProcessor()
{
    ShaderPreprocessor::deleteInstance();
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
    syncBuffer.prepareToPlay(1u << Parameters::LOG2_GPU_BUFFER_SIZE, samplesPerBlock, sampleRate);
}

void MultiMeterAudioProcessor::releaseResources()
{
    syncBuffer.releaseResources();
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
    return true;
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

SyncBuffer& MultiMeterAudioProcessor::getSyncBuffer()
{
    return syncBuffer;
}

//===================================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{

#ifndef LEA_DEBUG
    for (const auto& frag : FragmentSource::fragmentFilenames)
    {
        File file = FragmentSource::fragmentShadersDirectory.getChildFile(frag.first);

        if (!file.existsAsFile())
        {
            file.create();
            file.replaceWithText(frag.second);
        }
    }
#endif

    return new MultiMeterAudioProcessor();
}

