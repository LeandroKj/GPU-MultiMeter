#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
MultiMeterAudioProcessorEditor::MultiMeterAudioProcessorEditor(MultiMeterAudioProcessor& p, AudioProcessorValueTreeState& apvts)
    : AudioProcessorEditor(&p)
    , mainComponent(p.getSyncBuffer(), apvts)
{

    lookandfeel.reset(new MultiMeterLookAndFeel());
    mainComponent.setLookAndFeel(lookandfeel.get());

    addAndMakeVisible(mainComponent);
    setSize(1000, 600);

}

MultiMeterAudioProcessorEditor::~MultiMeterAudioProcessorEditor()
{
    mainComponent.setLookAndFeel(nullptr);
}

MultiMeterAudioProcessorEditor::MultiMeterLookAndFeel::MultiMeterLookAndFeel()
{
    Colour textColor = Parameters::BACKGROUNDCOLOR.contrasting(1.0f);
    setColour(Label::ColourIds::textColourId, textColor);
    setColour(Slider::ColourIds::textBoxTextColourId, textColor);
    setColour(TextButton::ColourIds::textColourOnId, textColor);
    setColour(TextButton::ColourIds::textColourOffId, textColor);
    setColour(TextButton::ColourIds::buttonOnColourId, Parameters::BASECOLOR);
    setColour(TextButton::ColourIds::buttonColourId, Parameters::BASECOLOR.brighter(0.7f));
}

void MultiMeterAudioProcessorEditor::MultiMeterLookAndFeel::drawButtonBackground(Graphics& g, Button& button, const Colour& backgroundColour, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    g.setColour(findColour(button.getToggleState() ? TextButton::ColourIds::buttonOnColourId : TextButton::ColourIds::buttonColourId));
    g.fillRoundedRectangle(button.getLocalBounds().toFloat(), 6.0f);

    g.setColour(findColour(juce::ResizableWindow::backgroundColourId));
    g.drawRoundedRectangle(button.getLocalBounds().toFloat(), 6.0f, 2.0f);
}

Slider::SliderLayout MultiMeterAudioProcessorEditor::MultiMeterLookAndFeel::getSliderLayout(Slider& sl)
{
    Rectangle<int> slider = sl.getLocalBounds() / Point<int>(2, 1);
    Rectangle<int> text = slider.translated(slider.getWidth(), 0);
    return {slider, text};
}