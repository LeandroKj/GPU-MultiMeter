#pragma once

#include <JuceHeader.h>
#include "SyncBuffer.h"
#include "GLThread.h"
#include "RDWindow.h"
#include "SharedOpenGLContextManager.h"
#include "GPUAudioEngine.h"

//==============================================================================

class MultiMeterAudioProcessorEditor
    : public juce::AudioProcessorEditor
{
public:
    MultiMeterAudioProcessorEditor(MultiMeterAudioProcessor&);

    //==============================================================================

private:

    //Context owner
    class MultiMeterMainComponent
        : public SharedOpenGLContextManager
        , private ActionListener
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

        void availableAudioCallback() override;

        //OpenGL resources
        OpenGLAudioProcessor gpuAudioProcessor;
        GPUMemory sharedMemory;

        SyncBuffer& syncBuffer;

        Component rdControls;
        TextButton showRDButton;
        SafePointer<RDWindow> rdWindow;

        void updateSampleRate();

    };

    MultiMeterMainComponent mainComponent;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultiMeterAudioProcessorEditor)
};
