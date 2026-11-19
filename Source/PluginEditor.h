#pragma once

#include <JuceHeader.h>
#include "SyncBuffer.h"
#include "RDWindow.h"
#include "SharedOpenGLContextManager.h"
#include "GPUAudioEngine.h"
#include "FFTComponent.h"

//==============================================================================

typedef AudioProcessorValueTreeState::SliderAttachment SliderAttachment;

class MultiMeterAudioProcessorEditor
    : public juce::AudioProcessorEditor
{
public:
    MultiMeterAudioProcessorEditor(MultiMeterAudioProcessor&, AudioProcessorValueTreeState&);
    ~MultiMeterAudioProcessorEditor();

    //==============================================================================

private:

    //Context owner
    class MultiMeterMainComponent
        : public SharedOpenGLContextManager
        , private ActionListener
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
            SharedContextOpenGLComponent rmsComponent;
            DBTicks ticks;
            Slider RTSlider;
            std::unique_ptr<SliderAttachment> rtAttachment;

        MultiMeterGroupComponent waveGroup;
            SharedContextOpenGLComponent waveform;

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

        //ActionListener
        void actionListenerCallback(const String& message) override;

        //Timer
        void timerCallback() override;

        //OpenGL resources
        OpenGLAudioProcessor gpuAudioProcessor;
        GPUMemory sharedMemory;

        SyncBuffer& syncBuffer;

        void updateSampleRate();

        AudioProcessorValueTreeState& valueTree;

        float releaseTime = Parameters::defaultRT;

        void parameterChanged(const String& paramID, float newValue) override;

    };

    class MultiMeterLookAndFeel
        : public LookAndFeel_V4
    {
    public:

        MultiMeterLookAndFeel();

        void drawButtonBackground(Graphics& g,
            Button& button,
            const Colour& backgroundColour,
            bool	shouldDrawButtonAsHighlighted,
            bool	shouldDrawButtonAsDown) override;

        Slider::SliderLayout getSliderLayout(Slider& sl) override;

    };

    std::unique_ptr<MultiMeterLookAndFeel> lookandfeel;

    MultiMeterMainComponent mainComponent;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultiMeterAudioProcessorEditor)
};
