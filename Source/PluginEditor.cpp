#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
MultiMeterAudioProcessorEditor::MultiMeterAudioProcessorEditor(MultiMeterAudioProcessor& p, AudioProcessorValueTreeState& apvts)
    : AudioProcessorEditor(&p)
    , mainComponent(p.getSyncBuffer(), apvts)
{

    static_assert(GPU_BUFFER_SIZE >= 128
        && (GPU_BUFFER_SIZE & (GPU_BUFFER_SIZE - 1)) == 0
        );

    lookandfeel.reset(new MultiMeterLookAndFeel());
    mainComponent.setLookAndFeel(lookandfeel.get());

    addAndMakeVisible(mainComponent);
    setSize(1000, 600);

}

MultiMeterAudioProcessorEditor::~MultiMeterAudioProcessorEditor()
{
    mainComponent.setLookAndFeel(nullptr);
}

MultiMeterAudioProcessorEditor::MultiMeterMainComponent::MultiMeterMainComponent(SyncBuffer& buf, AudioProcessorValueTreeState& apvts)
    : rmsComponent("RMS.frag")
    , waveform("Waveform.frag")
    , syncBuffer(buf)
    , showRDButton("Start RD sim")
    , valueTree(apvts)
{
    Parameters::addListenerToAllParameters(valueTree, this);

    //Waveform
    addAndMakeVisible(waveGroup);
    waveGroup.addAndMakeVisible(waveform);

    //Meters
    addAndMakeVisible(dbMeters);
    dbMeters.addAndMakeVisible(rmsComponent);
    dbMeters.addAndMakeVisible(fftGroup);
    dbMeters.addAndMakeVisible(ticks);
        ticks.setRange(6, 6, -90);
    dbMeters.addAndMakeVisible(RTSlider);
        RTSlider.setSliderStyle(Slider::SliderStyle::RotaryHorizontalVerticalDrag);
        rtAttachment.reset(new SliderAttachment(valueTree, Parameters::nameRT, RTSlider));

    //RD
    showRDButton.onClick = [this] {

        rdWindow.deleteAndZero();
        rdWindow = SafePointer<RDWindow>(new RDWindow({ sharedContext, sharedMemory }, valueTree));

    };
    rdControls.addAndMakeVisible(RDKSlider);
        RDKSlider.setSliderStyle(Slider::SliderStyle::RotaryHorizontalVerticalDrag);
        rdkAttachment.reset(new SliderAttachment(valueTree, Parameters::nameRDK, RDKSlider));

    rdControls.addAndMakeVisible(RDFSlider);
        RDFSlider.setSliderStyle(Slider::SliderStyle::RotaryHorizontalVerticalDrag);
        rdfAttachment.reset(new SliderAttachment(valueTree, Parameters::nameRDF, RDFSlider));

    rdControls.addAndMakeVisible(RDSpeedSlider);
        RDSpeedSlider.setSliderStyle(Slider::SliderStyle::RotaryHorizontalVerticalDrag);
        rdspeedAttachment.reset(new SliderAttachment(valueTree, Parameters::nameRDSpeed, RDSpeedSlider));

    addAndMakeVisible(rdControls);
    rdControls.addAndMakeVisible(showRDButton);

    //Info
    addAndMakeVisible(infoSection);
    infoSection.addAndMakeVisible(fpsLabel);

    startOpenGL();
}

MultiMeterAudioProcessorEditor::MultiMeterMainComponent::~MultiMeterMainComponent()
{
    Parameters::removeListenerToAllParameters(valueTree, this);

    rdWindow.deleteAndZero();

    shutdownBeforeDeleting();
}

bool MultiMeterAudioProcessorEditor::MultiMeterMainComponent::prepare()
{
    bool ok = true;

    ok = ok && gpuAudioProcessor.prepareToPlay();
    gpuAudioProcessor.setDBRange(-90.0f, 6.0f);

    //SSBO=====================================
    ok = ok && sharedMemory.addSSBO(10, SSBOFormat::gpubuffer | SSBOFormat::stereo, SSBOName::audio);
    ok = ok && sharedMemory.addSSBO(5, SSBOFormat::stereo, SSBOName::features);
    ok = ok && sharedMemory.addSSBO(2, SSBOFormat::gpubuffer | SSBOFormat::stereo | SSBOFormat::complex | SSBOFormat::doubles, SSBOName::fftaux);

    ok = ok && sharedMemory.addSSBO(2 * GPU_BUFFER_SIZE_BYTES, SSBOName::twiddles);
    ok = ok && sharedMemory.fillSSBO(SSBOName::twiddles, 0, 2 * GPU_BUFFER_SIZE_BYTES, gpuAudioProcessor.generateTwiddleFactors().data());

    {
        MessageManagerLock lk;
        syncBuffer.addActionListener(this);
        startTimer(500);
    }

    updateSampleRate();

    return ok;
}

void MultiMeterAudioProcessorEditor::MultiMeterMainComponent::free()
{
    {
        MessageManagerLock lk;
        syncBuffer.removeActionListener(this);
        stopTimer();
    }

    gpuAudioProcessor.releaseResources();
    sharedMemory.releaseResources();
}

void MultiMeterAudioProcessorEditor::MultiMeterMainComponent::resized()
{
    dbMeters.setBoundsRelative(0.2f, 0.2f, 0.8f, 0.8f);
        fftGroup.setBoundsRelative(0.0f, 0.0f, 0.725f, 1.0f);
        ticks.setBoundsRelative(0.725f, 0.0f, 0.05f, 1.0f);
        ticks.setBounds(ticks.getBounds().withTrimmedTop(45));
        rmsComponent.setBoundsRelative(0.775f, 0.0f, 0.225f, 1.0f);
        rmsComponent.setBounds(ticks.getBounds().withRight(rmsComponent.getParentWidth()).withLeft(ticks.getRight()));
        RTSlider.setSize(100, 50);
        RTSlider.setCentrePosition(ticks.getBounds().getCentre().withY(20));

    rdControls.setBoundsRelative(0.0f, 0.2f, 0.2f, 0.8f);
        showRDButton.setSize(130, 30);
        showRDButton.setCentreRelative(0.5f, 0.2f);
        RDKSlider.setBoundsRelative(0.0f, 0.0f, 1.0f, 0.25f);
        RDKSlider.setCentreRelative(0.5f, 0.4f);
        RDFSlider.setBoundsRelative(0.0f, 0.0f, 1.0f, 0.25f);
        RDFSlider.setCentreRelative(0.5f, 0.6f);
        RDSpeedSlider.setBoundsRelative(0.0f, 0.0f, 1.0f, 0.25f);
        RDSpeedSlider.setCentreRelative(0.5f, 0.8f);

    waveGroup.setBoundsRelative(0.2f, 0.0f, 0.8f, 0.2f);
        waveform.setBoundsRelative(0.0f, 0.0f, 1.0f, 1.0f);

    infoSection.setBoundsRelative(0.0f, 0.0f, 0.2f, 0.2f);
        fpsLabel.setCentreRelative(0.5f, 0.5f);
        fpsLabel.setSize(100, 30);
}

void MultiMeterAudioProcessorEditor::MultiMeterMainComponent::parentSizeChanged()
{
    setBounds(2, 2, getParentWidth() - 5, getParentHeight() - 5);
}

void MultiMeterAudioProcessorEditor::MultiMeterMainComponent::actionListenerCallback(const String& message)
{
    if (message == "samplerate") {

        updateSampleRate();
    }
    else if (message == "audioavailable")
    {
        syncBuffer.executeOnNextBuffer(sharedContext, [this](const float* const* audioData)
            {
                if (sharedMemory.fillSSBO(SSBOName::audio, 0, GPU_BUFFER_SIZE_BYTES, audioData[0])
                    && sharedMemory.fillSSBO(SSBOName::audio, GPU_BUFFER_SIZE_BYTES, GPU_BUFFER_SIZE_BYTES, audioData[1]))
                {
                    //Servono dei controlli per capire se gli indici superano le capacità degli SSBO

                    //lr2ms

                    //BMS
                    gpuAudioProcessor.bmsComputer(0, 3, 1, 2);
                    gpuAudioProcessor.toNormalizedDB(1, 4);
                    gpuAudioProcessor.bufferSmoother(4, 5, true);

                    //RMS & brightness
                    gpuAudioProcessor.rmsComputer(0, 6, 0);
                    gpuAudioProcessor.lr2ms(0, 7);
                    gpuAudioProcessor.rmsComputer(7, 6, 1);
                    //gpuAudioProcessor.highPassFilter(1, 2, 2);
                    //gpuAudioProcessor.rmsComputer(2, 4, 1);
                }
        });
    }
}

void MultiMeterAudioProcessorEditor::MultiMeterMainComponent::timerCallback()
{
    fpsLabel.setText("FPS: " + String(getGLFps(), 2), NotificationType::dontSendNotification);
}

void MultiMeterAudioProcessorEditor::MultiMeterMainComponent::updateSampleRate()
{
    float alpha = exp(-1.0f / ((float)(syncBuffer.getSampleRate() / (double)(GPU_BUFFER_SIZE)) * releaseTime));

    sharedContext.executeOnGLThread([this, alpha](OpenGLContext&) {
        gpuAudioProcessor.setSmoothingAlpha(alpha);
    }, false);
}

void MultiMeterAudioProcessorEditor::MultiMeterMainComponent::parameterChanged(const String& paramID, float newValue)
{
    if (paramID == Parameters::nameRT)
    {
        releaseTime = newValue;
        updateSampleRate();
    }
}

MultiMeterAudioProcessorEditor::MultiMeterLookAndFeel::MultiMeterLookAndFeel()
{
    Colour textColor = Colours::black.contrasting(1.0f);
    setColour(Label::ColourIds::textColourId, textColor);
    setColour(TextButton::ColourIds::textColourOnId, textColor);
    setColour(TextButton::ColourIds::textColourOffId, textColor);
    setColour(TextButton::ColourIds::buttonOnColourId, BASECOLOR);
    setColour(TextButton::ColourIds::buttonColourId, BASECOLOR.brighter(0.7f));
}

void MultiMeterAudioProcessorEditor::MultiMeterLookAndFeel::drawButtonBackground(Graphics& g, Button& button, const Colour& backgroundColour, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    g.setColour(findColour(button.getToggleState() ? TextButton::ColourIds::buttonOnColourId : TextButton::ColourIds::buttonColourId));
    g.fillRoundedRectangle(button.getLocalBounds().toFloat(), 6.0f);

    g.setColour(findColour(juce::ResizableWindow::backgroundColourId));
    g.drawRoundedRectangle(button.getLocalBounds().toFloat(), 6.0f, 2.0f);
}

Slider::SliderLayout MultiMeterAudioProcessorEditor::MultiMeterLookAndFeel::getSliderLayout(Slider& sl)
{
    Rectangle<int> slider = sl.getLocalBounds() / Point<int>(2, 1);
    Rectangle<int> text = slider.translated(slider.getWidth(), 0);
    return {slider, text};
}

void MultiMeterAudioProcessorEditor::MultiMeterMainComponent::MultiMeterGroupComponent::paintOverChildren(Graphics& g)
{
    g.setColour(findColour(juce::ResizableWindow::backgroundColourId));
    g.drawRoundedRectangle(getLocalBounds().expanded(2, 2).toFloat(), 10.0f, 10);
}

void MultiMeterAudioProcessorEditor::MultiMeterMainComponent::DBTicks::setRange(int ceil, int interval, int floor)
{
    dBceiling = ceil;
    range = dBceiling - floor;
    dBinterval = interval;

}

void MultiMeterAudioProcessorEditor::MultiMeterMainComponent::DBTicks::paint(Graphics & g)
{
    g.setFont(9.0f);
    float relativeBaseLine = g.getCurrentFont().getAscent();

    RectangleList<float> rectList;

    //Linea verticale
    rectList.addWithoutMerging(Rectangle<float>(3, 0, 5, getHeight()));

    //Tacca speciale del ceiling
    rectList.addWithoutMerging(Rectangle<float>(0.0f, 0.0f, getWidth(), 2));
    g.drawSingleLineText(String(dBceiling), 10, 2 + relativeBaseLine, Justification::left);

    g.setColour(Colours::black);

    int overshoot = dBceiling % dBinterval;
    int dB = dBceiling - overshoot;
    float onedBHeight = (float)getHeight() / range;
    float ticksDistance = dBinterval * onedBHeight;

    for (Rectangle<float> line(0.0f, overshoot * onedBHeight, getWidth(), 2);
        line.getCentreY() < getHeight();
        line.translate(0.0f, ticksDistance))
    {
        g.drawSingleLineText(String(dB), 10, line.getBottom() + relativeBaseLine, Justification::left);
        dB -= dBinterval;
        rectList.addWithoutMerging(line);
    }

    g.setColour(Colours::white);
    g.fillRectList(rectList);
}
