/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Meters.h"

//==============================================================================
/**
*/
class MultiMeterAudioProcessorEditor  : public juce::AudioProcessorEditor
{
public:
    MultiMeterAudioProcessorEditor (MultiMeterAudioProcessor&, AudioProcessorValueTreeState&);
    ~MultiMeterAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    MultiMeterAudioProcessor& audioProcessor;

    AudioProcessorValueTreeState& valueTree;

    StereoMeter envMeterComponent;
    StereoMeter rmsMeterComponent;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultiMeterAudioProcessorEditor)
};
