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
    ThreshMeter       peakMeterComponent;
    Slider          RTSlider;
    Slider          PRTSlider;
    Slider          threshSlider;

    std::unique_ptr<SliderAttachment> RTAttachment;
    std::unique_ptr<SliderAttachment> PRTAttachment;
    std::unique_ptr<SliderAttachment> threshAttachment;

    void parameterChanged(const String& paramID, float newValue) override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultiMeterAudioProcessorEditor)
};
