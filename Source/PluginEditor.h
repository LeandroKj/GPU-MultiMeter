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

    AudioRenderer* getRenderer();

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:

    OpenGLContext openGLContext;
    AudioRenderer renderer;

    MultiMeterAudioProcessor& audioProcessor;

    AudioProcessorValueTreeState& valueTree;

    MultiChannelPeakMeter   envMeterComponent;
    MultiChannelPeakMeter   multiBandMeterComponent;
    ThreshMeter             peakMeterComponent;

    Slider          RTSlider;
    Slider          PRTSlider;
    Slider          threshSlider;
    Slider          resSlider;
    Slider          cutoffSlider;

    std::unique_ptr<SliderAttachment> RTAttachment;
    std::unique_ptr<SliderAttachment> PRTAttachment;
    std::unique_ptr<SliderAttachment> threshAttachment;
    std::unique_ptr<SliderAttachment> resAttachment;
    std::unique_ptr<SliderAttachment> cutoffAttachment;

    void parameterChanged(const String& paramID, float newValue) override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultiMeterAudioProcessorEditor)
};
