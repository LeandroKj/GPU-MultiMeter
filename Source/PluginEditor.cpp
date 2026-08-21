#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
MultiMeterAudioProcessorEditor::MultiMeterAudioProcessorEditor(MultiMeterAudioProcessor& p, AudioProcessorValueTreeState& apvts)
    : AudioProcessorEditor(&p)
    , audioProcessor(p)
    , valueTree(apvts)
    , envMeterComponent(2, 60, Parameters::defaultReleaseTime / 1000.0f)
    , peakMeterComponent(60, Parameters::defaultPeakReleaseTime / 1000.0f, Decibels::decibelsToGain(Parameters::defaultThresh))
    , multiBandMeterComponent(16, 60, Parameters::defaultReleaseTime / 1000.0f)
    , openGLContext()
{
    Parameters::addListenerToAllParameters(apvts, this);

    setSize(500, 400);

    openGLContext.setRenderer(&renderer);
    openGLContext.attachTo(*this);

}

MultiMeterAudioProcessorEditor::~MultiMeterAudioProcessorEditor()
{
    openGLContext.detach();
}

//==============================================================================

void MultiMeterAudioProcessorEditor::parameterChanged(const String& paramID, float newValue)
{
    if (paramID == "RT")
    {
        envMeterComponent.setReleaseTime(newValue / 1000.0f);
    }

    if (paramID == "PRT")
    {
        peakMeterComponent.setReleaseTime(newValue / 1000.0f);
    }
}

AudioRenderer* MultiMeterAudioProcessorEditor::getRenderer()
{
    return &renderer;
}

//==============================================================================
void MultiMeterAudioProcessorEditor::paint (juce::Graphics& g)
{
    //g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void MultiMeterAudioProcessorEditor::resized()
{
}
