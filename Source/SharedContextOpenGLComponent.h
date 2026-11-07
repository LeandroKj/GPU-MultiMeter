#pragma once

#include <JuceHeader.h>

class SharedOpenGLContextManager;

class SharedContextOpenGLComponent
    : public Component
{
public:
    SharedContextOpenGLComponent(const std::string& fragmentfilepath);

    void reallocateGPUResources();
    void renderQuad();
    void freeGPUResources();

    void paint(Graphics& g) override;
    void setGlOwner(Component* owner);

protected:
    void drawNewFrame();

    virtual bool initialise(OpenGLShaderProgram& shader) { return true; };
    virtual void render() { drawNewFrame(); };
    virtual void shutdown() {};

    void setShader(OpenGLShaderProgram* shad);
    void setDefaultShader();

private:
    OpenGLShaderProgram* setShader(const String& source);
    std::unique_ptr<OpenGLShaderProgram> ownedFragmentShader = nullptr;
    OpenGLShaderProgram* fragmentShaderToUse;
    String code;

    Atomic<bool> initialised = false;

    void resized() override;
    void moved() override;

    Rectangle<float> openGLViewPort;
    Atomic<bool> shouldUpdateViewPort = false;
    Component* glOwner = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SharedContextOpenGLComponent);

};
