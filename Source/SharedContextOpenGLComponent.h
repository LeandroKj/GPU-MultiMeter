#pragma once

#include <JuceHeader.h>

#include "GPUAudioEngine.h"
#include "GPUMemory.h"
#include "SyncBuffer.h"
#include "MetersManager.h"

class SharedContextOpenGLComponent
    : public Component
{
public:
    SharedContextOpenGLComponent(const std::string& fragmentfilepath);
    virtual ~SharedContextOpenGLComponent() {};

    void updateDPIScaleFactor();

    void reallocateGPUResources();
    void renderQuad();
    void freeGPUResources();

protected:
    void drawNewFrame();

    virtual bool initialise(OpenGLShaderProgram& shader) { return true; };
    virtual void render() { drawNewFrame(); };
    virtual void shutdown() {};

    OpenGLShaderProgram* getShader() const;

private:
    OpenGLShaderProgram* setShader(const String& source);
    std::unique_ptr<OpenGLShaderProgram> fragmentShader = nullptr;
    String code;

    void drawErrorPage();

    //float fps = 1.0f;
    //uint32 lastSnap = 0;

    Atomic<bool> initialised = false;

    void resized() override;
    void moved() override;

    void updateViewPort();
    Rectangle<int> physicalOpenGLViewPort;
    Atomic<bool> shouldUpdateScale = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SharedContextOpenGLComponent);

};
