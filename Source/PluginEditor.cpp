#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
MultiMeterAudioProcessorEditor::MultiMeterAudioProcessorEditor(MultiMeterAudioProcessor& p)
    : AudioProcessorEditor(&p)
    , mainComponent(p.getSyncBuffer())
{

    static_assert(GPU_BUFFER_SIZE >= 128
        && (GPU_BUFFER_SIZE & (GPU_BUFFER_SIZE - 1)) == 0
        );




    addAndMakeVisible(mainComponent);
    setSize(700, 500);

}

MultiMeterAudioProcessorEditor::MultiMeterMainComponent::MultiMeterMainComponent(SyncBuffer& buf)
    : rmsComponent("RMS.frag")
    , waveComponent("Waveform.frag")
    , syncBuffer(buf)
    , gpuAudioProcessor(buf)
    , showRDButton("Show RD sim")
{
    showRDButton.onClick = [this] {

        rdWindow.deleteAndZero();
        rdWindow = SafePointer<RDWindow>(new RDWindow({ sharedContext, sharedMemory }));

    };

    addAndMakeVisible(rmsComponent);
    addAndMakeVisible(waveComponent);

    addAndMakeVisible(showRDButton);

    startOpenGL();
}

MultiMeterAudioProcessorEditor::MultiMeterMainComponent::~MultiMeterMainComponent()
{
    rdWindow.deleteAndZero();
    shutdownBeforeDeleting();
}

bool MultiMeterAudioProcessorEditor::MultiMeterMainComponent::prepare()
{
    bool ok = true;

    ok = ok && gpuAudioProcessor.prepareToPlay(*OpenGLContext::getCurrentContext());

    //SSBO=====================================
    ok = ok && sharedMemory.addSSBO(5, SSBOFormat::gpubuffer | SSBOFormat::stereo, SSBOName::audio);
    ok = ok && sharedMemory.addSSBO(5, SSBOFormat::stereo, SSBOName::features);
    ok = ok && sharedMemory.addSSBO(2, SSBOFormat::gpubuffer | SSBOFormat::stereo | SSBOFormat::complex | SSBOFormat::doubles, SSBOName::fftaux);
    ok = ok && sharedMemory.addSSBO(2 * GPU_BUFFER_SIZE_BYTES, SSBOName::twiddles);

    ok = ok && sharedMemory.fillSSBO(SSBOName::twiddles, 0, GPU_BUFFER_SIZE_BYTES, gpuAudioProcessor.generateTwiddleFactors().data());

    MessageManagerLock lk;
    syncBuffer.addChangeListener(this);

    return ok;
}

void MultiMeterAudioProcessorEditor::MultiMeterMainComponent::free()
{
    {
        MessageManagerLock lk;
        syncBuffer.removeChangeListener(this);
    }

    gpuAudioProcessor.releaseResources();
    sharedMemory.releaseResources();
}

void MultiMeterAudioProcessorEditor::MultiMeterMainComponent::resized()
{
    rmsComponent.setBoundsRelative(0.8f, 0.15f, 0.18f, 0.85f);
    waveComponent.setBoundsRelative(0.5f, 0.25f, 0.5f, 0.5f);
    showRDButton.setCentreRelative(0.25f, 0.5f);
    showRDButton.setSize(80, 30);
}

void MultiMeterAudioProcessorEditor::MultiMeterMainComponent::changeListenerCallback(ChangeBroadcaster* source)
{
    if (&syncBuffer == dynamic_cast<SyncBuffer*>(source))
    {
        sharedContext.executeOnGLThread([this](OpenGLContext& ctx) {

            InterProcessLock::ScopedLockType GLLock(lock);

            if (auto audioData = syncBuffer.getNextBuffer())
            {
                if (sharedMemory.fillSSBO(SSBOName::audio, 0, GPU_BUFFER_SIZE_BYTES, audioData[0])
                    && sharedMemory.fillSSBO(SSBOName::audio, GPU_BUFFER_SIZE_BYTES, GPU_BUFFER_SIZE_BYTES, audioData[1]))
                {
                    processAudio();
                }
            }

            }, false);
    }
}

void MultiMeterAudioProcessorEditor::MultiMeterMainComponent::processAudio()
{
    //Servono dei controlli per capire se gli indici superano le capacità degli SSBO
    
    //lr2ms
    
    gpuAudioProcessor.bmsComputer(0, 1, 2);
    gpuAudioProcessor.rmsComputer(0, 4, 0);
    gpuAudioProcessor.highPassFilter(0, 3, 2);
    gpuAudioProcessor.rmsComputer(3, 4, 1);
}

//Component::SafePointer<RDWindow> MultiMeterAudioProcessor::newRDWindow()
//{
//    //Questa operazione può essere tranquillamente eseguita dal processor perchè viene chiamata dal message thread, non dall'audio thread
//    rdWindow.deleteAndZero();
//    rdWindow = Component::SafePointer(new RDWindow(syncBuffer));
//    return rdWindow;
//}
//
//Component::SafePointer<RDWindow> MultiMeterAudioProcessor::getRDWindow()
//{
//    return rdWindow;
//}


