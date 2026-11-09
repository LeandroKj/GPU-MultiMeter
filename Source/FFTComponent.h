#pragma once

#include <JuceHeader.h>

#include "SharedContextOpenGLComponent.h"
#include "ComputeShaderProgram.h"

static class FFTComponent
    : public SharedContextOpenGLComponent
{
public:
    FFTComponent();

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
