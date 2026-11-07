#pragma once

#include <JuceHeader.h>

#include "SharedContextOpenGLComponent.h"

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

    OpenGLTexture texture;
    std::unique_ptr<OpenGLShaderProgram> spectrogamShader;
    unsigned int writeHead = 0;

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

    void buttonClicked(Button* butt) {};
    void buttonStateChanged(Button* butt);

    FFTComponent fftDisplayer;

    TextButton simplefftButton;
    TextButton spectrogramButton;
};
