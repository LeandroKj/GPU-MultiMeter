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
    , private OpenGLAudioManager
    , private Timer
{

public:
    RDComponent(SyncBuffer& buf);

    ~RDComponent();

private:

    //OpenGLAudioManager methods
    virtual bool prepare()      override;
    virtual void process()      override;
    virtual void release()      override;

    //SharedContextOpenGLComponent methods
    virtual bool initialise()   override;
    virtual void render()       override;
    virtual void shutdown()     override;

    void timerCallback() override;

    RDSimulator rdSimulator;
    std::unique_ptr<OpenGLShaderProgram> gridDisplayer;

    Atomic<bool> shouldUpdateGrid = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RDComponent);

};