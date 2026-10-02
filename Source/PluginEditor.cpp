#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
MultiMeterAudioProcessorEditor::MultiMeterAudioProcessorEditor(MultiMeterAudioProcessor& p)// , OpenGLContext& context)
    : AudioProcessorEditor(&p)
    , renderer(p.getSyncBuffer())
{

    //openGLContext.setOpenGLVersionRequired(juce::OpenGLContext::openGL4_3);
    openGLContext.setRenderer(&renderer);
    openGLContext.setComponentPaintingEnabled(false);
    openGLContext.attachTo(*this);
    setSize(1000, 800);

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
