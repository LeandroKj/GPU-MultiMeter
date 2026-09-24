#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
MultiMeterAudioProcessorEditor::MultiMeterAudioProcessorEditor(MultiMeterAudioProcessor& p)// , OpenGLContext& context)
    : AudioProcessorEditor(&p)
    , audioProcessor(p)
    , openGLContext()
    , renderer(p)
{

    //openGLContext.setOpenGLVersionRequired(juce::OpenGLContext::openGL4_3);
    openGLContext.setRenderer(&renderer);
    openGLContext.setComponentPaintingEnabled(false);
    openGLContext.attachTo(*this);
    setSize(800, 600);

}

MultiMeterAudioProcessorEditor::~MultiMeterAudioProcessorEditor()
{
    openGLContext.detach();
}

//==============================================================================

MultiMeterRenderer* MultiMeterAudioProcessorEditor::getRenderer()
{
    return &renderer;
}

void MultiMeterAudioProcessorEditor::resized()
{
    renderer.updateDPIScaleFactor();
}

void MultiMeterAudioProcessorEditor::setScaleFactor(float newScale)
{
}

//void MultiMeterAudioProcessorEditor::paint(Graphics& g)
//{}
