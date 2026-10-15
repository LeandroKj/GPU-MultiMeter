#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
MultiMeterAudioProcessorEditor::MultiMeterAudioProcessorEditor(MultiMeterAudioProcessor& p)// , OpenGLContext& context)
    : AudioProcessorEditor(&p)
    , processor(p)
{

    static_assert(GPU_BUFFER_SIZE >= 128
        && (GPU_BUFFER_SIZE & (GPU_BUFFER_SIZE - 1)) == 0
        );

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
