#pragma once

#include <JuceHeader.h>

#include "PluginParameters.h"
#include "Followers.h"
#include "Filters.h"

//==============================================================================
class MultiMeterAudioProcessor  : public juce::AudioProcessor, public AudioProcessorValueTreeState::Listener
{
public:
    //==============================================================================
    MultiMeterAudioProcessor();
    ~MultiMeterAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

public:

    struct SyncInfo
    {
        void* chPtr = nullptr;
        int rdCh = -1;
        unsigned int numSamples = 0;
    };

    SyncInfo getReadChannelSyncInfo();
    void setLastReadChannel(int ch);

private:

    AudioProcessorValueTreeState parameters;

    void parameterChanged(const String& paramID, float newValue) override;

    void MultiMeterAudioProcessor::copyAudioToSyncBuffer(const AudioBuffer<float>& buffer);
    AudioBuffer<float> syncBuffer;
    Atomic<int> writeChannel = 0;
    Atomic<int> readChannel = -1;
    Atomic<int> lastReadChannel = -1;

    int wFrameCount = 0;
    int rFrameCount = 0;


    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultiMeterAudioProcessor)
};
