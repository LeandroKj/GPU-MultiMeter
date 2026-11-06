#include "SharedContextOpenGLComponent.h"
#include "ShaderPreprocessor.h"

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

void SharedContextOpenGLComponent::paintOverChildren(Graphics& g)
{
    if (!initialised.get())
    {
        g.fillAll(Colours::grey);
        g.setColour(Colours::black);
        g.drawText("Errore di compilazione shader - " + getName(), getLocalBounds().toFloat(), Justification::centred);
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
    gl::glBegin(gl::GL_LINES);
    gl::glColor3f(1.0f, 0.0f, 0.0f);
    gl::glVertex2f(openGLViewPort.getX(), openGLViewPort.getBottom());
    gl::glVertex2f(openGLViewPort.getRight(), openGLViewPort.getY());
    gl::glVertex2f(openGLViewPort.getX(), openGLViewPort.getY());
    gl::glVertex2f(openGLViewPort.getRight(), openGLViewPort.getBottom());
    gl::glEnd();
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

    gl::glBegin(gl::GL_QUADS);
    gl::glTexCoord2f(0.0f, 0.0f); gl::glVertex2f(openGLViewPort.getX(), openGLViewPort.getBottom());
    gl::glTexCoord2f(0.0f, 1.0f); gl::glVertex2f(openGLViewPort.getX(), openGLViewPort.getY());
    gl::glTexCoord2f(1.0f, 1.0f); gl::glVertex2f(openGLViewPort.getRight(), openGLViewPort.getY());
    gl::glTexCoord2f(1.0f, 0.0f); gl::glVertex2f(openGLViewPort.getRight(), openGLViewPort.getBottom());
    gl::glEnd();
}
