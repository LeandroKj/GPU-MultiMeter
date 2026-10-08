#include "Meter.h"
#include "ComputeShaderProgram.h"

Meter::Meter(const OpenGLContext& context, const std::string& vertexFilepath, const std::string& fragmentFilepath)
    : screenShaderProgram(context)
    , parentComponent(context.getTargetComponent())

{
    initialized = initialized && screenShaderProgram.addVertexShader(ComputeShaderProgram::readShader(vertexFilepath));
    initialized = initialized && screenShaderProgram.addFragmentShader(ComputeShaderProgram::readShader(fragmentFilepath));
    initialized = initialized && screenShaderProgram.link();

}

Meter::~Meter() {}

void Meter::draw()
{
    if (parentComponent == nullptr) { return; }

    screenShaderProgram.use();

    drawQuad(corners);

}

void Meter::setSize(float w, float h) {

    size[0] = w;
    size[1] = h;
    resized();
}

void Meter::setNormalizedPosition(float x, float y)
{
    corners.L = x;
    corners.D = y;
    resized();
}

void Meter::updateDPIScaleFactor()
{
    if (parentComponent == nullptr) { return; }
    DPIScaleFactor = parentComponent->getPeer()->getPlatformScaleFactor();
    resized();
}

bool Meter::isInitialized()
{
    return initialized;
}

OpenGLShaderProgram& Meter::TEMPORARYgetProgram()
{
    return screenShaderProgram;
}

void Meter::resized()
{

    if (parentComponent == nullptr) { return; }

    float W = (float)(parentComponent->getWidth()) * DPIScaleFactor;
    float H = (float)(parentComponent->getHeight()) * DPIScaleFactor;

    corners.R = corners.L + 2.0f * size[0] / W;
    corners.U = corners.D + 2.0f * size[1] / H;

}

void Meter::drawQuad(const NormalizedCorners corn)
{
    using namespace juce::gl;

    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(corn.L, corn.D);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(corn.L, corn.U);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(corn.R, corn.U);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(corn.R, corn.D);
    glEnd();

}