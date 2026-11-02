#pragma once

#include <JuceHeader.h>
#include "SyncBuffer.h"
#include "RDComponent.h"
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
        , private ChangeListener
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

        //ChangeListener
        void changeListenerCallback(ChangeBroadcaster* source) override;
        void processAudio();

        //OpenGL resources
        OpenGLAudioProcessor gpuAudioProcessor;
        GPUMemory sharedMemory;

        SyncBuffer& syncBuffer;

        Component rdControls;
        TextButton showRDButton;
        SafePointer<RDWindow> rdWindow;

    };

    MultiMeterMainComponent mainComponent;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultiMeterAudioProcessorEditor)
};
