#include "SharedContextOpenGLComponent.h"
#include "ShaderPreprocessor.h"

SharedContextOpenGLComponent::SharedContextOpenGLComponent(const std::string& fragmentfilepath)
{
    SharedResourcePointer<ShaderPreprocessor> preprocessor;
    code = preprocessor->readAndParseShader(fragmentfilepath);

    setName(fragmentfilepath);
    setOpaque(true);
}

void SharedContextOpenGLComponent::reallocateGPUResources()
{
    if (auto context = OpenGLContext::getCurrentContext())
    {
        freeGPUResources();

        if (fragmentShaderToUse = setShader(code))
        {
            fragmentShaderToUse->use();
            initialised.set(initialise(*fragmentShaderToUse));
            return;
        }
    }

    jassertfalse;

}

void SharedContextOpenGLComponent::renderQuad()
{
    if (initialised.get())
    {
        render();
    }
}

void SharedContextOpenGLComponent::freeGPUResources()
{
    //Deve stare in cima
    initialised.set(false);

    //Derived-specific
    shutdown();

    ownedFragmentShader.reset();
}

void SharedContextOpenGLComponent::paint(Graphics& g)
{
    if (!initialised.get())
    {
        g.fillAll(Colours::grey);
        g.setColour(Colours::black);
        g.drawText("Errore di compilazione shader - " + getName(), getLocalBounds().toFloat(), Justification::centred);
    }
}

void SharedContextOpenGLComponent::setGlOwner(Component* owner)
{
    glOwner = owner;
}

OpenGLShaderProgram* SharedContextOpenGLComponent::setShader(const String& source)
{

    ownedFragmentShader.reset(new OpenGLShaderProgram(*OpenGLContext::getCurrentContext()));
    bool ok = true;

    //Qui sarebbe meglio trovare un modo di avere l'oggetto vertex shader già caricato in memoria come Shader Object
    //Per fare ciò bisognerebbe creare un wrapper apposta per le fragment shader senza usare quello di juce
    ok = ok && ownedFragmentShader->addVertexShader(ShaderPreprocessor::getVertexSource());
    ok = ok && ownedFragmentShader->addFragmentShader(source);
    ok = ok && ownedFragmentShader->link();

    if (ok) {
        return ownedFragmentShader.get();
    }

    return nullptr;
}

void SharedContextOpenGLComponent::setShader(OpenGLShaderProgram* shad)
{
    fragmentShaderToUse = shad;
}

void SharedContextOpenGLComponent::setDefaultShader()
{
    setShader(ownedFragmentShader.get());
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
    if (!fragmentShaderToUse) { return; }

    fragmentShaderToUse->use();

    if (Component* parent = getParentComponent();
        glOwner && shouldUpdateViewPort.compareAndSetBool(false, true))
    {
        openGLViewPort = glOwner->getLocalArea(parent, getBounds().toFloat()) * 2.0f;
        openGLViewPort /= Point<float>(glOwner->getWidth(), glOwner->getHeight());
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
