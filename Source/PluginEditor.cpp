/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
MultiMeterAudioProcessorEditor::MultiMeterAudioProcessorEditor (MultiMeterAudioProcessor& p, AudioProcessorValueTreeState& apvts)
    : AudioProcessorEditor (&p)
    , audioProcessor (p)
    , valueTree(apvts)
{
    envMeterComponent.setBounds(38, 88, 16, 232);
    addAndMakeVisible(envMeterComponent);
    envMeterComponent.connectTo(audioProcessor.envelope[0], audioProcessor.envelope[1]);

    rmsMeterComponent.setBounds(88, 88, 16, 232);
    addAndMakeVisible(rmsMeterComponent);
    rmsMeterComponent.connectTo(audioProcessor.RMS[0], audioProcessor.RMS[1]);

    setSize(120, 400);
}

MultiMeterAudioProcessorEditor::~MultiMeterAudioProcessorEditor()
{
}

//==============================================================================
void MultiMeterAudioProcessorEditor::paint (juce::Graphics& g)
{
    // (Our component is opaque, so we must completely fill the background with a solid colour)
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void MultiMeterAudioProcessorEditor::resized()
{
    // This is generally where you'll want to lay out the positions of any
    // subcomponents in your editor..
}
