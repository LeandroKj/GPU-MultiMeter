#pragma once

#include <JuceHeader.h>

#include "OpenGLComponent.h"
#include "RDSimulator.h"

enum StereoFeaturesIndex
{
    rms,
    postHpRms,
    hpLastSample
};

class RDComponent
    : public OpenGLComponent
    , private Timer
{

public:
    RDComponent(AudioProcessorValueTreeState& apvts);

private:

    //SharedContextOpenGLComponent methods
    virtual bool initialise(OpenGLShaderProgram& shader)   override;
    virtual void render()       override;
    virtual void shutdown()     override;

    void timerCallback() override;

    RDSimulator rdSimulator;

    Atomic<bool> shouldUpdateGrid = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RDComponent);

};