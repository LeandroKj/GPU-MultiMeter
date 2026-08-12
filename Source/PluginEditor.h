#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Meters.h"

//==============================================================================

typedef AudioProcessorValueTreeState::SliderAttachment SliderAttachment;

class MultiMeterAudioProcessorEditor  : public juce::AudioProcessorEditor, public AudioProcessorValueTreeState::Listener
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

    StereoVUMeter   envMeterComponent;
    Slider          RTSlider;

    std::unique_ptr<SliderAttachment> RTAttachment;

    void parameterChanged(const String& paramID, float newValue) override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultiMeterAudioProcessorEditor)
};
