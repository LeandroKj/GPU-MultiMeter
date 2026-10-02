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
    //if (!initialized) { MultiMeterRenderer::drawErrorPage(corners); return; }

    screenShaderProgram.use();

    screenShaderProgram.setUniformMat3("u_NormalizationMatrix", normMatrix.getRawDataPointer(), 1, true);

    drawQuad(corners);

}

void Meter::setSize(float w, float h) {

    size[0] = w;
    size[1] = h;
    updateNormalizationMatrix();
}

void Meter::setNormalizedPosition(float x, float y)
{
    corners.L = x;
    corners.D = y;
    updateNormalizationMatrix();
}

void Meter::updateDPIScaleFactor()
{
    if (parentComponent == nullptr) { return; }
    DPIScaleFactor = parentComponent->getPeer()->getPlatformScaleFactor();
    updateNormalizationMatrix();
}

bool Meter::isInitialized()
{
    return initialized;
}

OpenGLShaderProgram& Meter::TEMPORARYgetProgram()
{
    return screenShaderProgram;
}

void Meter::updateNormalizationMatrix()
{

    //Sarebbe meglio se la gestione della matrice fosse in un file separato con una funzione che poi tutte le fragmentShader chiamano
    //Oppure ancora meglio in Vertex.vert
    if (parentComponent == nullptr) { return; }

    float W = (float)(parentComponent->getWidth()) * DPIScaleFactor;
    float H = (float)(parentComponent->getHeight()) * DPIScaleFactor;

    corners.R = corners.L + 2.0f * size[0] / W;
    corners.U = corners.D + 2.0f * size[1] / H;

    float transMatrixData[9] = { 1.0f, 0.0f,    -((1.0f + corners.L) * W * 0.5),
                                0.0f, 1.0f,     -((1.0f + corners.D) * H * 0.5),
                                0.0f, 0.0f,     1.0f };

    float scaleMatrixData[9] = { 1.0f / size[0],    0.0f,           0.0f,
                                    0.0f,              1.0f / size[1], 0.0f,
                                    0.0f,              0.0f,           1.0f };

    normMatrix = dsp::Matrix<float>(3, 3, scaleMatrixData) * dsp::Matrix<float>(3, 3, transMatrixData);

}

void Meter::drawQuad(const NormalizedCorners corn)
{
    using namespace juce::gl;

    glBegin(GL_QUADS);
    glVertex2f(corn.L, corn.U);
    glVertex2f(corn.R, corn.U);
    glVertex2f(corn.R, corn.D);
    glVertex2f(corn.L, corn.D);
    glEnd();

}