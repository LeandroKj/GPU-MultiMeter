#pragma once

#include <JuceHeader.h>
#include "SyncBuffer.h"
#include "Renderer.h"

//==============================================================================

typedef AudioProcessorValueTreeState::SliderAttachment SliderAttachment;

class MultiMeterAudioProcessorEditor
    : public juce::AudioProcessorEditor
{
public:
    MultiMeterAudioProcessorEditor(MultiMeterAudioProcessor&);
    ~MultiMeterAudioProcessorEditor() override;

    MultiMeterRenderer* getRenderer();

    //==============================================================================
    void resized() override;
    void setScaleFactor(float newScale) override;

private:

    OpenGLContext openGLContext;
    MultiMeterRenderer renderer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultiMeterAudioProcessorEditor)
};
