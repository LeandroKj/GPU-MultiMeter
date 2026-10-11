#pragma once

#include <JuceHeader.h>
#include "SyncBuffer.h"
#include "RDComponent.h"
#include "RDWindow.h"

//==============================================================================

typedef AudioProcessorValueTreeState::SliderAttachment SliderAttachment;

class MultiMeterAudioProcessorEditor
    : public juce::AudioProcessorEditor
{
public:
    MultiMeterAudioProcessorEditor(MultiMeterAudioProcessor&);
    ~MultiMeterAudioProcessorEditor() override;

    //==============================================================================
    void resized() override;
    void setScaleFactor(float newScale) override;

private:

    MultiMeterAudioProcessor& processor;

    Component::SafePointer<RDWindow> rdWindow;
    TextButton showRDButton {"Show interactive RD simulation"};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultiMeterAudioProcessorEditor)
};
