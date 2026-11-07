#pragma once

#include <JuceHeader.h>
#include "SyncBuffer.h"
#include "RDWindow.h"
#include "SharedOpenGLContextManager.h"
#include "GPUAudioEngine.h"
#include "FFTComponent.h"

//==============================================================================

class MultiMeterAudioProcessorEditor
    : public juce::AudioProcessorEditor
{
public:
    MultiMeterAudioProcessorEditor(MultiMeterAudioProcessor&);
    ~MultiMeterAudioProcessorEditor();

    //==============================================================================

private:

    //Context owner
    class MultiMeterMainComponent
        : public SharedOpenGLContextManager
        , private ActionListener
        , private Timer
    {
    public:
        MultiMeterMainComponent(SyncBuffer&);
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

        //Groups
        MultiMeterGroupComponent dbMeters;
            FFTGroup fftGroup;
            SharedContextOpenGLComponent rmsComponent;

        MultiMeterGroupComponent waveGroup;
            SharedContextOpenGLComponent waveform;

        MultiMeterGroupComponent rdControls;
            TextButton showRDButton;
            SafePointer<RDWindow> rdWindow;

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
            bool	shouldDrawButtonAsDown);

    };

    std::unique_ptr<MultiMeterLookAndFeel> lookandfeel;

    MultiMeterMainComponent mainComponent;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultiMeterAudioProcessorEditor)
};
