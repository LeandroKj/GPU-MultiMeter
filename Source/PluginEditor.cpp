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
{
    Parameters::addListenerToAllParameters(apvts, this);

    /*envMeterComponent.setBounds(38, 88, 16, 232);
    addAndMakeVisible(envMeterComponent);
    envMeterComponent.connectChannel(0, audioProcessor.envelope[0]);
    envMeterComponent.connectChannel(1, audioProcessor.envelope[1]);


    peakMeterComponent.setBounds(68, 88, 16, 16);
    addAndMakeVisible(peakMeterComponent);
    peakMeterComponent.connectChannel(0, audioProcessor.threshPeak);*/

    /*multiBandMeterComponent.setBounds(38, 88, 400, 232);
    addAndMakeVisible(multiBandMeterComponent);
    multiBandMeterComponent.connectToVector(audioProcessor.multiBandDetector.getValuesVector());*/
    
    /*RTSlider.setSliderStyle(Slider::SliderStyle::LinearHorizontal);
    RTSlider.setTextBoxStyle(Slider::TextBoxBelow, false, 80, 20);
    RTSlider.setBounds(8, 16, 104, 48);
    addAndMakeVisible(RTSlider);
    RTAttachment.reset(new SliderAttachment(valueTree, "RT", RTSlider));

    PRTSlider.setSliderStyle(Slider::SliderStyle::LinearHorizontal);
    PRTSlider.setTextBoxStyle(Slider::TextBoxBelow, false, 80, 20);
    PRTSlider.setBounds(200, 16, 104, 48);
    addAndMakeVisible(PRTSlider);
    PRTAttachment.reset(new SliderAttachment(valueTree, "PRT", PRTSlider));

    threshSlider.setSliderStyle(Slider::SliderStyle::LinearHorizontal);
    threshSlider.setTextBoxStyle(Slider::TextBoxBelow, false, 80, 20);
    threshSlider.setBounds(200, 120, 104, 48);
    addAndMakeVisible(threshSlider);
    threshAttachment.reset(new SliderAttachment(valueTree, "THRESH", threshSlider));

    cutoffSlider.setSliderStyle(Slider::SliderStyle::LinearHorizontal);
    cutoffSlider.setTextBoxStyle(Slider::TextBoxBelow, false, 80, 20);
    cutoffSlider.setBounds(10, 350, 400, 30);
    addAndMakeVisible(cutoffSlider);
    cutoffAttachment.reset(new SliderAttachment(valueTree, "CUTOFF", cutoffSlider));

    resSlider.setSliderStyle(Slider::SliderStyle::LinearHorizontal);
    resSlider.setTextBoxStyle(Slider::TextBoxBelow, false, 80, 20);
    resSlider.setBounds(200, 200, 104, 48);
    addAndMakeVisible(resSlider);
    resAttachment.reset(new SliderAttachment(valueTree, "RES", resSlider));*/

    setSize(500, 400);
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

    if (paramID == "PRT")
    {
        peakMeterComponent.setReleaseTime(newValue / 1000.0f);
    }
}

//==============================================================================
void MultiMeterAudioProcessorEditor::paint (juce::Graphics& g)
{
    //g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void MultiMeterAudioProcessorEditor::resized()
{
}
