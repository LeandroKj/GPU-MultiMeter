#pragma once

#include <JuceHeader.h>

#include "SharedContextOpenGLComponent.h"
#include "ComputeShaderProgram.h"


static class FFTComponent
    : public SharedContextOpenGLComponent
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

    const unsigned int MAX_FFT_HISTORY_STORED_BUFFERS = 1u << 9u;
    const float INV_MAX_FFT_HISTORY_STORED_BUFFERS = 1.0f / (float)MAX_FFT_HISTORY_STORED_BUFFERS;
    unsigned int fftBlockSize;
    unsigned int numSpectrogramWorkGroups;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FFTComponent);
};

class FFTGroup
    : public Component
    , public Button::Listener
{
public:
    FFTGroup();
    ~FFTGroup();

    void resized();

private:

    void buttonClicked(Button* butt) override {};
    void buttonStateChanged(Button* butt) override;

    FFTComponent fftDisplayer;

    TextButton simplefftButton;
    TextButton spectrogramButton;
};
