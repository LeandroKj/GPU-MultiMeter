#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Renderer.h"

//==============================================================================

typedef AudioProcessorValueTreeState::SliderAttachment SliderAttachment;

class MultiMeterAudioProcessorEditor
    : public juce::AudioProcessorEditor
{
public:
    MultiMeterAudioProcessorEditor(MultiMeterAudioProcessor&);//), OpenGLContext& context);
    ~MultiMeterAudioProcessorEditor() override;

    MultiMeterRenderer* getRenderer();

    //==============================================================================
    void resized() override;
    void setScaleFactor(float newScale) override;

private:

    OpenGLContext openGLContext;
    MultiMeterRenderer renderer;

    MultiMeterAudioProcessor& audioProcessor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultiMeterAudioProcessorEditor)
};
