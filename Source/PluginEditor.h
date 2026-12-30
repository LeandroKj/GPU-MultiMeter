#pragma once

#include <JuceHeader.h>
#include "MultiMeterMainComponent.h"
#include "PluginProcessor.h"

//==============================================================================

class MultiMeterAudioProcessorEditor
    : public juce::AudioProcessorEditor
{
public:
    MultiMeterAudioProcessorEditor(MultiMeterAudioProcessor&, AudioProcessorValueTreeState&);
    ~MultiMeterAudioProcessorEditor();

    //==============================================================================

private:

    class MultiMeterLookAndFeel
        : public LookAndFeel_V4
    {
    public:

        MultiMeterLookAndFeel();

        void drawButtonBackground(Graphics& g,
            Button& button,
            const Colour& backgroundColour,
            bool	shouldDrawButtonAsHighlighted,
            bool	shouldDrawButtonAsDown) override;

        Slider::SliderLayout getSliderLayout(Slider& sl) override;

    };

    std::unique_ptr<MultiMeterLookAndFeel> lookandfeel;

    MultiMeterMainComponent mainComponent;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultiMeterAudioProcessorEditor)
};
