#include "MultiMeterMainComponent.h"

MultiMeterMainComponent::MultiMeterMainComponent(SyncBuffer& buf, AudioProcessorValueTreeState& apvts)
    : rmsComponent("RMS.frag")
    , waveform("Waveform.frag")
    , gpuAudioProcessor(buf, sharedContext)
    , showRDButton("Start RD sim")
    , valueTree(apvts)
    , fftGroup(apvts)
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
        rdWindow = SafePointer<RDWindow>(new RDWindow({ sharedContext, gpuAudioProcessor.getMemory()}, valueTree));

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

MultiMeterMainComponent::~MultiMeterMainComponent()
{
    Parameters::removeListenerToAllParameters(valueTree, this);

    rdWindow.deleteAndZero();

    shutdownBeforeDeleting();
}

bool MultiMeterMainComponent::prepare()
{
    bool ok = true;

    ok = ok && gpuAudioProcessor.prepareToPlay(Parameters::LOG2_GPU_BUFFER_SIZE, 16, 15, 0);
    gpuAudioProcessor.setDBNormalizationRange(-90.0f, 6.0f);
    gpuAudioProcessor.setProcessingFunction([](GPUAudioProcessor::Engine& engine)
        {
            //BMS
            engine.bmsComputer(0, 3, 1, 2);
            engine.toNormalizedDB(1, 4);
            engine.bufferSmoother(4, 5, true);

            //RMS & brightness
            engine.rmsComputer(0, 0, 1);
            engine.highPassFilter(0, 6, 2);
            engine.brightnessComputer(0, 6, 3);

            engine.lr2ms(0, 7);
            engine.rmsComputer(7, 4, 5);
            engine.highPassFilter(7, 8, 6);
            engine.brightnessComputer(4, 8, 7);
        });

    {
        MessageManagerLock lk;
        startTimer(500);
    }

    return ok;
}

void MultiMeterMainComponent::free()
{
    {
        MessageManagerLock lk;
        stopTimer();
    }

    gpuAudioProcessor.releaseResources();
}

void MultiMeterMainComponent::resized()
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

void MultiMeterMainComponent::parentSizeChanged()
{
    setBounds(2, 2, getParentWidth() - 5, getParentHeight() - 5);
}

void MultiMeterMainComponent::timerCallback()
{
    fpsLabel.setText("FPS: " + String(getGLFps(), 2), NotificationType::dontSendNotification);
}

void MultiMeterMainComponent::parameterChanged(const String& paramID, float newValue)
{
    if (paramID == Parameters::nameRT)
    {
        gpuAudioProcessor.setReleaseTime(newValue);
    }
}

void MultiMeterMainComponent::MultiMeterGroupComponent::paintOverChildren(Graphics& g)
{
    g.setColour(findColour(juce::ResizableWindow::backgroundColourId));
    g.drawRoundedRectangle(getLocalBounds().expanded(2, 2).toFloat(), 10.0f, 10);
}

void MultiMeterMainComponent::DBTicks::setRange(int ceil, int interval, int floor)
{
    dBceiling = ceil;
    range = dBceiling - floor;
    dBinterval = interval;

}

void MultiMeterMainComponent::DBTicks::paint(Graphics & g)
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
