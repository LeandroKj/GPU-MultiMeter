#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
MultiMeterAudioProcessorEditor::MultiMeterAudioProcessorEditor(MultiMeterAudioProcessor& p, AudioProcessorValueTreeState& apvts)
    : AudioProcessorEditor(&p)
    , audioProcessor(p)
    , valueTree(apvts)
    , openGLContext()
    , renderer(p)
{
    Parameters::addListenerToAllParameters(apvts, this);


    //openGLContext.setOpenGLVersionRequired(juce::OpenGLContext::openGL4_3);
    openGLContext.setRenderer(&renderer);
    openGLContext.attachTo(*this);
    setSize(800, 600);

}

MultiMeterAudioProcessorEditor::~MultiMeterAudioProcessorEditor()
{
    openGLContext.detach();
}

//==============================================================================

void MultiMeterAudioProcessorEditor::parameterChanged(const String& paramID, float newValue)
{
}

MultiMeterRenderer* MultiMeterAudioProcessorEditor::getRenderer()
{
    return &renderer;
}

//==============================================================================
void MultiMeterAudioProcessorEditor::paint (juce::Graphics& g)
{
}

void MultiMeterAudioProcessorEditor::resized()
{
    renderer.updateDPIScaleFactor();
}

void MultiMeterAudioProcessorEditor::setScaleFactor(float newScale)
{
}
