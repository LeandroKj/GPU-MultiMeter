#include "SharedContextOpenGLComponent.h"

using namespace juce::gl;

SharedContextOpenGLComponent::SharedContextOpenGLComponent(const std::string& fragmentfilepath)
    : code(ShaderPreprocessor::parseShader(fragmentfilepath))
{
    setName(fragmentfilepath);
    setOpaque(false);
}

void SharedContextOpenGLComponent::updateDPIScaleFactor()
{
	//if (!initialised.get()) { return; }

	MeterManager::updateDPIScaleFactor();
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

OpenGLShaderProgram* SharedContextOpenGLComponent::setShader(const String& source)
{
    if (auto context = OpenGLContext::getCurrentContext())
    {
        fragmentShader.reset(new OpenGLShaderProgram(*context));
        bool ok = true;

        //Qui sarebbe meglio trovare un modo di avere l'oggetto vertex shader già caricato in memoria come Shader Object
        ok = ok && fragmentShader->addVertexShader(ShaderPreprocessor::parseShader("Vertex.vert"));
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
    glVertex2f(-1.0f, -1.0f);
    glVertex2f(1.0f, 1.0f);
    glVertex2f(-1.0f, 1.0f);
    glVertex2f(1.0f, -1.0f);
    glEnd();
}

void SharedContextOpenGLComponent::resized()
{
    updateViewPort();

}

void SharedContextOpenGLComponent::moved()
{
    updateViewPort();
}

void SharedContextOpenGLComponent::updateViewPort()
{
    Rectangle<int> bounds = getBounds();

    physicalOpenGLViewPort = Rectangle<int>(bounds.getX(), getParentHeight() - bounds.getBottom(), getWidth(), getHeight());

    shouldUpdateScale.set(true);
}

//void SharedContextOpenGLComponent::drawFps()
//{
//    auto snap = Time::getMillisecondCounter();
//    fps = 1000.0f / (float)(snap - lastSnap);
//    lastSnap = snap;
//
//    glBegin(GL_LINES);
//
//    for (float y = 0.0f; y < 1.0f; y += 0.1f)
//    {
//        glVertex2f(0.90f, y);
//        glVertex2f(0.95f, y);
//    }
//
//    glVertex2f(0.920f, (fps / 10000.0f));
//    glVertex2f(0.920f, 0.0f);
//    glVertex2f(0.925f, (fps / 1000.0f));
//    glVertex2f(0.925f, 0.0f);
//    glVertex2f(0.930f, (fps / 100.0f));
//    glVertex2f(0.930f, 0.0f);
//
//    glVertex2f(0.915f, 480.0f / (float)GPU_BUFFER_SIZE);
//    glVertex2f(0.935f, 480.0f / (float)GPU_BUFFER_SIZE);
//
//    glEnd();
//}

void SharedContextOpenGLComponent::drawNewFrame()
{
    fragmentShader->use();
    
    if (shouldUpdateScale.compareAndSetBool(false, true))
    {
        physicalOpenGLViewPort *= OpenGLContext::getCurrentContext()->getRenderingScale();
    }

    glViewport(physicalOpenGLViewPort.getX(), physicalOpenGLViewPort.getY()
            , physicalOpenGLViewPort.getWidth(), physicalOpenGLViewPort.getHeight());
    //glViewport(scale * 125, 125, 250, 250);

    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(-1.0f, -1.0f);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(-1.0f, 1.0f);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(1.0f, 1.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(1.0f, -1.0f);
    glEnd();
}
