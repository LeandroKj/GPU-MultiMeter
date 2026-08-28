#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Renderer.h"

//==============================================================================

typedef AudioProcessorValueTreeState::SliderAttachment SliderAttachment;

class MultiMeterAudioProcessorEditor  : public juce::AudioProcessorEditor, public AudioProcessorValueTreeState::Listener
{
public:
    MultiMeterAudioProcessorEditor (MultiMeterAudioProcessor&, AudioProcessorValueTreeState&);
    ~MultiMeterAudioProcessorEditor() override;

    MultiMeterRenderer* getRenderer();

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;
    void setScaleFactor(float newScale) override;

private:

    OpenGLContext openGLContext;
    MultiMeterRenderer renderer;

    MultiMeterAudioProcessor& audioProcessor;

    AudioProcessorValueTreeState& valueTree;

    void parameterChanged(const String& paramID, float newValue) override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultiMeterAudioProcessorEditor)
};
