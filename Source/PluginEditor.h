#pragma once

#include <JuceHeader.h>
#include "SyncBuffer.h"
#include "RDWindow.h"
#include "SharedOpenGLContextManager.h"
#include "GPUAudioEngine.h"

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
        MultiMeterGroupComponent waveGroup;
        MultiMeterGroupComponent rdControls;
            TextButton showRDButton;
            SafePointer<RDWindow> rdWindow;
        MultiMeterGroupComponent infoSection;
            Label fpsLabel;

        //GL components
        SharedContextOpenGLComponent rmsComponent;
        SharedContextOpenGLComponent waveform;
        SharedContextOpenGLComponent fftDisplayer;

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

    };

    std::unique_ptr<MultiMeterLookAndFeel> lookandfeel;

    MultiMeterMainComponent mainComponent;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultiMeterAudioProcessorEditor)
};
