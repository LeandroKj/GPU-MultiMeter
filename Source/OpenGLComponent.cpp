#include "OpenGLComponent.h"
#include "ShaderPreprocessor.h"

OpenGLComponent::OpenGLComponent(const std::string& fragmentfilepath)
{
    SharedResourcePointer<ShaderPreprocessor> preprocessor;
    code = preprocessor->readAndParseShader(fragmentfilepath);

    setName(fragmentfilepath);
    setOpaque(true);
}

void OpenGLComponent::reallocateGPUResources()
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

void OpenGLComponent::renderQuad()
{
    if (initialised.get())
    {
        render();
    }
}

void OpenGLComponent::freeGPUResources()
{
    //Deve stare in cima
    initialised.set(false);

    //Derived-specific
    shutdown();

    ownedFragmentShader.reset();
}

void OpenGLComponent::paint(Graphics& g)
{
    if (!initialised.get())
    {
        g.fillAll(Colours::grey);
        g.setColour(Colours::black);
        g.drawFittedText("Shader compilation error\n" + getName(), getLocalBounds(), Justification::centred, 10);
    }
}

void OpenGLComponent::setGlOwner(Component* owner)
{
    glOwner = owner;
}

OpenGLShaderProgram* OpenGLComponent::setShader(const String& source)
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

void OpenGLComponent::setShader(OpenGLShaderProgram* shad)
{
    fragmentShaderToUse = shad;
}

void OpenGLComponent::setDefaultShader()
{
    setShader(ownedFragmentShader.get());
}

void OpenGLComponent::resized()
{
    shouldUpdateViewPort.set(true);
}

void OpenGLComponent::moved()
{
    shouldUpdateViewPort.set(true);
}

void OpenGLComponent::drawNewFrame()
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
