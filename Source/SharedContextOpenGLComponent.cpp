#include "SharedContextOpenGLComponent.h"
#include "ShaderPreprocessor.h"

using namespace juce::gl;

SharedContextOpenGLComponent::SharedContextOpenGLComponent(const std::string& fragmentfilepath)
    : code(ShaderPreprocessor::readAndParseShader(fragmentfilepath))
{
    setName(fragmentfilepath);
    setOpaque(true);
}

void SharedContextOpenGLComponent::reallocateGPUResources()
{

    freeGPUResources();

    if (auto sh = setShader(code))
    {
        sh->use();
        initialised.set(initialise(*sh));
        return;
    }

    jassertfalse;

}

void SharedContextOpenGLComponent::renderQuad()
{
    if (!initialised.get())
    {
        drawErrorPage();
        return;
    }

    render();

}

void SharedContextOpenGLComponent::freeGPUResources()
{
    //Deve stare in cima
    initialised.set(false);

    //Derived-specific
    shutdown();

    fragmentShader.reset();
}

void SharedContextOpenGLComponent::paint(Graphics& g)
{
    if (!initialised.get())
    {
        g.fillAll(Colours::grey);
        g.setColour(Colours::black);
        g.drawText("Errore di compilazione - " + getName(), getLocalBounds().toFloat(), Justification::centred);
    }
    else {
        g.setColour(Colours::orange.withAlpha(0.5f));
        g.fillRoundedRectangle(getLocalBounds().toFloat(), 7.0f);
        g.setColour(Colours::black);
        g.drawRoundedRectangle(getLocalBounds().toFloat(), 10.0f, 3);
    }
}

OpenGLShaderProgram* SharedContextOpenGLComponent::setShader(const String& source)
{
    if (auto context = OpenGLContext::getCurrentContext())
    {
        fragmentShader.reset(new OpenGLShaderProgram(*context));
        bool ok = true;

        //Qui sarebbe meglio trovare un modo di avere l'oggetto vertex shader già caricato in memoria come Shader Object
        //Per fare ciò bisognerebbe creare un wrapper apposta per le fragment shader senza usare quello di juce
        ok = ok && fragmentShader->addVertexShader(ShaderPreprocessor::getVertexSource());
        ok = ok && fragmentShader->addFragmentShader(source);
        ok = ok && fragmentShader->link();

        if (ok) {
            return fragmentShader.get();
        }
    }

    return nullptr;
}

OpenGLShaderProgram* SharedContextOpenGLComponent::getShader() const
{
    return fragmentShader.get();
}

void SharedContextOpenGLComponent::drawErrorPage()
{
    glBegin(GL_LINES);
    glColor3f(1.0f, 0.0f, 0.0f);
    glVertex2f(openGLViewPort.getX(), openGLViewPort.getBottom());
    glVertex2f(openGLViewPort.getRight(), openGLViewPort.getY());
    glVertex2f(openGLViewPort.getX(), openGLViewPort.getY());
    glVertex2f(openGLViewPort.getRight(), openGLViewPort.getBottom());
    glEnd();
}

void SharedContextOpenGLComponent::resized()
{
    shouldUpdateViewPort.set(true);
}

void SharedContextOpenGLComponent::moved()
{
    shouldUpdateViewPort.set(true);
}

void SharedContextOpenGLComponent::drawNewFrame()
{
    fragmentShader->use();
    
    if (shouldUpdateViewPort.compareAndSetBool(false, true))
    {
        openGLViewPort = getBoundsInParent().toFloat() * 2.0f;
        openGLViewPort /= Point<float>(getParentWidth(), getParentHeight());
        openGLViewPort -= Point<float>(1.0f, 1.0f);
        openGLViewPort *= Point<float>(1.0f, -1.0f);
    }

    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(openGLViewPort.getX(), openGLViewPort.getBottom());
    glTexCoord2f(0.0f, 1.0f); glVertex2f(openGLViewPort.getX(), openGLViewPort.getY());
    glTexCoord2f(1.0f, 1.0f); glVertex2f(openGLViewPort.getRight(), openGLViewPort.getY());
    glTexCoord2f(1.0f, 0.0f); glVertex2f(openGLViewPort.getRight(), openGLViewPort.getBottom());
    glEnd();
}
