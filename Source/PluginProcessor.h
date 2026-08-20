#pragma once

#include <JuceHeader.h>

#include "GLWindow.h"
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
    Atomic<float> envelope[2];
    Atomic<float> RMS[2];
    Atomic<float> threshPeak;
    MultiBandMaxDetector multiBandDetector;

private:

    SimpleFilter bandPass;

    StereoRMSCalculator rmsFollower;

    AudioProcessorValueTreeState parameters;

    AudioBuffer<float> auxRMSBuffer;
    AudioBuffer<float> monoCopyBuffer;

    float peakDetectionThreshold;

    void parameterChanged(const String& paramID, float newValue) override;

    //GLFWwindow* windowPtr;
    //GLAudioWindow* glAudioWindow;

    OpenGLContext openGLContext; //Deve essere dichiarato prima del renderer
    AudioRenderer renderer;

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultiMeterAudioProcessor)
};
