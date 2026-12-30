#pragma once

#include "SharedContextManager.h"
#include "RDWindow.h"
#include "FFTComponent.h"
#include "GPUAudioProcessor.h"

typedef AudioProcessorValueTreeState::SliderAttachment SliderAttachment;

class MultiMeterMainComponent
    : public SharedContextManager
    , private Timer
    , public AudioProcessorValueTreeState::Listener
{
public:
    MultiMeterMainComponent(SyncBuffer&, AudioProcessorValueTreeState&);
    ~MultiMeterMainComponent();

    void resized() override;

    virtual void parentSizeChanged() override;

private:
    bool prepare() override;
    void free() override;


    //Il problema con l'utilizzo di un lookandfeel è che non esiste un "paintGroupOutlineOverChildren" da overridare
    class MultiMeterGroupComponent
        : public Component
    {
    public:
        void paintOverChildren(Graphics& g);
    };

    class DBTicks
        : public Component
    {
    public:

        void setRange(int ceil, int interval, int floor);

        void paint(Graphics& g) override;

    private:
        int dBceiling = 6;
        int dBinterval = 6;
        float range = 100;
    };

    //Groups
    MultiMeterGroupComponent dbMeters;
        FFTGroup fftGroup;
        OpenGLComponent rmsComponent;
        DBTicks ticks;
        Slider RTSlider;
        std::unique_ptr<SliderAttachment> rtAttachment;

    MultiMeterGroupComponent waveGroup;
        OpenGLComponent waveform;

    MultiMeterGroupComponent rdControls;
        TextButton showRDButton;
        SafePointer<RDWindow> rdWindow;
        Slider RDFSlider;
        std::unique_ptr<SliderAttachment> rdfAttachment;
        Slider RDKSlider;
        std::unique_ptr<SliderAttachment> rdkAttachment;
        Slider RDSpeedSlider;
        std::unique_ptr<SliderAttachment> rdspeedAttachment;

    MultiMeterGroupComponent infoSection;
        Label fpsLabel;

    //Timer
    void timerCallback() override;

    GPUAudioProcessor gpuAudioProcessor;

    AudioProcessorValueTreeState& valueTree;

    void parameterChanged(const String& paramID, float newValue) override;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MultiMeterMainComponent);

};