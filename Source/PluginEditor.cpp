#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
MultiMeterAudioProcessorEditor::MultiMeterAudioProcessorEditor(MultiMeterAudioProcessor& p, AudioProcessorValueTreeState& apvts)
    : AudioProcessorEditor(&p)
    , audioProcessor(p)
    , valueTree(apvts)
    , envMeterComponent(60, 0.25f)
{
    envMeterComponent.setBounds(38, 88, 16, 232);
    addAndMakeVisible(envMeterComponent);
    envMeterComponent.connectTo(audioProcessor.envelope[0], audioProcessor.envelope[1]);

    setSize(120, 400);
}

MultiMeterAudioProcessorEditor::~MultiMeterAudioProcessorEditor()
{
}

//==============================================================================

void MultiMeterAudioProcessorEditor::parameterChanged(const String& paramID, float newValue)
{
    if (paramID == "RT")
    {
        envMeterComponent.setReleaseTime(newValue);
    }
}

//==============================================================================
void MultiMeterAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void MultiMeterAudioProcessorEditor::resized()
{
    // This is generally where you'll want to lay out the positions of any
    // subcomponents in your editor..
}
