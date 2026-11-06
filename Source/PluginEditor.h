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

        GroupComponent rdControls;
        TextButton showRDButton;
        SafePointer<RDWindow> rdWindow;

        GroupComponent infoSection;
        Label fpsLabel;

        void updateSampleRate();

    };

    class MultiMeterLookAndFeel
        : public LookAndFeel_V4
    {
    public:

        MultiMeterLookAndFeel();

        void drawGroupComponentOutline(Graphics& g,
            int	w,
            int	h,
            const String& text,
            const Justification&,
            GroupComponent&) override;
    };

    std::unique_ptr<MultiMeterLookAndFeel> lookandfeel;

    MultiMeterMainComponent mainComponent;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultiMeterAudioProcessorEditor)
};
