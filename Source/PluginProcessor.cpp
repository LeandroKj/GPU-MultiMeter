#include "PluginProcessor.h"
#include "PluginEditor.h"

#include "GLWindow.h"

//==============================================================================
MultiMeterAudioProcessor::MultiMeterAudioProcessor()
    : parameters(*this, nullptr, "MultiMeter", Parameters::createrParameterLayout())
    , peakDetectionThreshold(0.7)
    , bandPass(getMainBusNumOutputChannels()
        , dsp::StateVariableFilter::Parameters<float>::Type::bandPass
        , Parameters::defaultResonance)
    , multiBandDetector(16)
{
    Parameters::addListenerToAllParameters(parameters, this);

    envelope[0].set(0.0f); envelope[1].set(0.0f);
    RMS[0].set(0.0f); RMS[1].set(0.0f);
    threshPeak.set(0.0f);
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
    auxRMSBuffer.setSize(2, samplesPerBlock);
    monoCopyBuffer.setSize(1, samplesPerBlock);
    bandPass.prepareToPlay(sampleRate, samplesPerBlock, 1000.0f);
    multiBandDetector.prepareToPlay(sampleRate, samplesPerBlock);

    /*windowPtr = GLAudioWindow::createWindow(1000, 500);
    glAudioWindow = new GLAudioWindow(windowPtr);
    glfwMakeContextCurrent(nullptr);*/
    
}

void MultiMeterAudioProcessor::releaseResources()
{
    auxRMSBuffer.setSize(0, 0);
    monoCopyBuffer.setSize(0, 0);
    multiBandDetector.releaseResources();

    //ASSOLUTAMENTE in questo ordine
    /*delete  &glAudioWindow;
    glfwTerminate();*/

}

void MultiMeterAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    auto numCh = buffer.getNumChannels();
    auto numSamples = buffer.getNumSamples();

    auto bufferData = buffer.getArrayOfReadPointers();

    //Metering

    if (buffer.getMagnitude(0, numSamples) > peakDetectionThreshold) { threshPeak.set(1.0f); }

    auxRMSBuffer.clear();
    monoCopyBuffer.clear();

    for (int ch = 0; ch < numCh; ch++)
    {
        monoCopyBuffer.addFrom(0, 0, bufferData[ch], numSamples);

        envelope[ch].set(jmax(buffer.getMagnitude(ch, 0, numSamples), envelope[ch].get()));

        auxRMSBuffer.copyFrom(ch, 0, buffer, ch, 0,numSamples);
        rmsFollower.calculate(auxRMSBuffer, ch, numSamples);
        RMS[ch].set(jmax(rmsFollower.getCalculatedValues(ch), RMS[ch].get()));
    }

    monoCopyBuffer.applyGain(1.0f / numCh);
    multiBandDetector.processMonoBlock(monoCopyBuffer);

    /*if(!glfwWindowShouldClose(windowPtr))
    {
        glfwMakeContextCurrent(windowPtr);
        glAudioWindow->copyAudioBufferToGPUMemory(buffer);
        glAudioWindow->draw();
    }*/

    renderer.renderOpenGL();

    //Processing
    //bandPass.processBlock(buffer);
    buffer.clear(); //MUTA L'AUDIO ATTENZIONE

}

//==============================================================================
bool MultiMeterAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* MultiMeterAudioProcessor::createEditor()
{
    auto ptr = new MultiMeterAudioProcessorEditor(*this, parameters);
    openGLContext.setRenderer(&renderer);
    openGLContext.attachTo(*ptr);
    return ptr;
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

void MultiMeterAudioProcessor::parameterChanged(const String& paramID, float newValue)
{
    if (paramID == "THRESH")
    {
        peakDetectionThreshold = Decibels::decibelsToGain(newValue);
    }

    if (paramID == "RES")
    {
        bandPass.setResonance(newValue);
    }

    if (paramID == "CUTOFF")
    {
        bandPass.setFrequencyHz(newValue);
    }

}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MultiMeterAudioProcessor();
}
