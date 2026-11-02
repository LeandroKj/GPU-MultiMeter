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
    setSize(1000, 600);

}

MultiMeterAudioProcessorEditor::MultiMeterMainComponent::MultiMeterMainComponent(SyncBuffer& buf)
    : rmsComponent("RMS.frag")
    , waveform("Waveform.frag")
    , syncBuffer(buf)
    , gpuAudioProcessor(buf)
    , showRDButton("Show RD sim")
    , fftDisplayer("FFTDisplayer.frag")
{
    showRDButton.onClick = [this] {

        rdWindow.deleteAndZero();
        rdWindow = SafePointer<RDWindow>(new RDWindow({ sharedContext, sharedMemory }));

    };

    addAndMakeVisible(rmsComponent);
    addAndMakeVisible(waveform);
    addAndMakeVisible(fftDisplayer);

    addAndMakeVisible(rdControls);
    rdControls.addAndMakeVisible(showRDButton);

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
    ok = ok && sharedMemory.fillSSBO(SSBOName::twiddles, 0, 2 * GPU_BUFFER_SIZE_BYTES, gpuAudioProcessor.generateTwiddleFactors().data());

    MessageManagerLock lk;
    syncBuffer.addActionListener(this);

    updateSampleRate();

    return ok;
}

void MultiMeterAudioProcessorEditor::MultiMeterMainComponent::free()
{
    {
        MessageManagerLock lk;
        syncBuffer.removeActionListener(this);
    }

    gpuAudioProcessor.releaseResources();
    sharedMemory.releaseResources();
}

void MultiMeterAudioProcessorEditor::MultiMeterMainComponent::resized()
{
    rmsComponent.setBoundsRelative(0.8f, 0.0f, 0.2f, 0.8f);
    fftDisplayer.setBoundsRelative(0.0f, 0.0f, 0.6f, 0.8f);

    rdControls.setBoundsRelative(0.6, 0.0f, 0.2f, 0.8f);
    showRDButton.setCentreRelative(0.5f, 0.5f);
    showRDButton.setSize(100, 30);

    waveform.setBoundsRelative(0.0, 0.8f, 1.0f, 0.2f);
}

void MultiMeterAudioProcessorEditor::MultiMeterMainComponent::parentSizeChanged()
{
    setBounds(2, 2, getParentWidth() - 5, getParentHeight() - 5);
}

void MultiMeterAudioProcessorEditor::MultiMeterMainComponent::actionListenerCallback(const String& message)
{
    if (message == "readbuffer")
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
    else if (message == "samplerate") {

        updateSampleRate();
    }
}

void MultiMeterAudioProcessorEditor::MultiMeterMainComponent::updateSampleRate()
{
    float audioFps = (float)(syncBuffer.getSampleRate() / (double)(GPU_BUFFER_SIZE));
    gpuAudioProcessor.setSmoothingAlpha(exp(-1.0f / (audioFps * RT)));
}

void MultiMeterAudioProcessorEditor::MultiMeterMainComponent::processAudio()
{
    //Servono dei controlli per capire se gli indici superano le capacità degli SSBO
    
    //lr2ms
    //gpuAudioProcessor.lr2ms(0, 1);

    //gpuAudioProcessor.fftComputer(0, 1, true);
    gpuAudioProcessor.bmsComputer(0, 3, 1, 2);
    gpuAudioProcessor.rmsComputer(0, 4, 0);
    //gpuAudioProcessor.highPassFilter(1, 2, 2);
    //gpuAudioProcessor.rmsComputer(2, 4, 1);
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


