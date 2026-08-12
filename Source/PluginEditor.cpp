#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
MultiMeterAudioProcessorEditor::MultiMeterAudioProcessorEditor(MultiMeterAudioProcessor& p, AudioProcessorValueTreeState& apvts)
    : AudioProcessorEditor(&p)
    , audioProcessor(p)
    , valueTree(apvts)
    , envMeterComponent(60, Parameters::defaultReleaseTime / 1000.0f)
{
    Parameters::addListenerToAllParameters(apvts, this);

    envMeterComponent.setBounds(38, 88, 16, 232);
    addAndMakeVisible(envMeterComponent);
    envMeterComponent.connectTo(audioProcessor.envelope[0], audioProcessor.envelope[1]);

    RTSlider.setSliderStyle(Slider::SliderStyle::LinearHorizontal);
    RTSlider.setTextBoxStyle(Slider::TextBoxBelow, false, 80, 20);
    RTSlider.setBounds(8, 16, 104, 48);
    addAndMakeVisible(RTSlider);
    RTAttachment.reset(new SliderAttachment(valueTree, "RT", RTSlider));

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
        envMeterComponent.setReleaseTime(newValue / 1000.0f);
    }
}

//==============================================================================
void MultiMeterAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void MultiMeterAudioProcessorEditor::resized()
{
}
