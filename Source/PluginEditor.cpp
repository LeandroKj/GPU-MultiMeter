#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
MultiMeterAudioProcessorEditor::MultiMeterAudioProcessorEditor(MultiMeterAudioProcessor& p)// , OpenGLContext& context)
    : AudioProcessorEditor(&p)
    , processor(p)
{
    addAndMakeVisible(showRDButton);

    showRDButton.onClick = [this, &p] {
            rdWindow = p.newRDWindow();
        };

    rdWindow = p.getRDWindow();

    setSize(500, 500);

}

MultiMeterAudioProcessorEditor::~MultiMeterAudioProcessorEditor()
{
}

//==============================================================================

void MultiMeterAudioProcessorEditor::resized()
{
    //renderer.updateDPIScaleFactor();
    showRDButton.setCentreRelative(0.5f, 0.5f);
    showRDButton.setSize(100,30);
}

void MultiMeterAudioProcessorEditor::setScaleFactor(float newScale)
{
}
