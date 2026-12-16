#pragma once

#include <JuceHeader.h>

#include "OpenGLComponent.h"
#include "ComputeShaderProgram.h"


static class FFTComponent
    : public OpenGLComponent
{
public:
    FFTComponent(unsigned int fftSize);

    void setFFTView(bool shouldShowSpectrogram);

private:

    //SharedContextOpenGLComponent methods
    virtual bool initialise(OpenGLShaderProgram& shader)   override;
    virtual void render()       override;
    virtual void shutdown()     override;

    GLuint spectro;
    std::unique_ptr<OpenGLShaderProgram> spectrogramShader;
    std::unique_ptr<ComputeShaderProgram> spectrogramUpdater;
    unsigned int writeHead = 0;

    Atomic<bool> spectrogramShown = false;
    void updateFFTView();

    const unsigned int MAX_FFT_HISTORY_STORED_BUFFERS = 1u << 9u;
    const float INV_MAX_FFT_HISTORY_STORED_BUFFERS = 1.0f / (float)MAX_FFT_HISTORY_STORED_BUFFERS;
    unsigned int fftBlockSize;
    unsigned int numSpectrogramWorkGroups;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FFTComponent);
};

class FFTGroup
    : public Component
    , public AudioProcessorValueTreeState::Listener
{
public:
    FFTGroup(AudioProcessorValueTreeState& apvts);
    ~FFTGroup();

    void resized();

private:

    void parameterChanged(const String& paramID, float newValue) override;
    AudioProcessorValueTreeState& valueTree;

    FFTComponent fftDisplayer;

    TextButton simplefftButton;
    TextButton spectrogramButton;
    std::unique_ptr<AudioProcessorValueTreeState::ButtonAttachment> spectrogramAttachment;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FFTGroup);
};
