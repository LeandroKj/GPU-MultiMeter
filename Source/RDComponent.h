#pragma once

#include <JuceHeader.h>

#include "ComputeShaderProgram.h"
#include "SharedContextOpenGLComponent.h"
#include "RDSimulation.h"

#include "Utilities.h"

enum StereoFeaturesIndex
{
    rms,
    postHpRms,
    hpLastSample
};

class RDComponent
    : public SharedContextOpenGLComponent
    , private Timer
{

public:
    RDComponent();

    void parentSizeChanged() override;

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