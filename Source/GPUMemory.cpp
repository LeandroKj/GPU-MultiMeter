#include "GPUMemory.h"

using namespace juce::gl;

bool GPUMemory::initialize(unsigned int blocksize, unsigned int numberOfFeatures, unsigned int numberOfStereoBuffers)
{
    blockSize = blocksize;

    bool ok = true;

    ok = ok && addSSBO(numberOfStereoBuffers, SSBOFormat::gpubuffer | SSBOFormat::stereo, SSBOName::audio);
    ok = ok && addSSBO(numberOfFeatures, SSBOFormat::stereo, SSBOName::features);
    ok = ok && addSSBO(2, SSBOFormat::gpubuffer | SSBOFormat::stereo | SSBOFormat::complex | SSBOFormat::doubles, SSBOName::fftaux);
               
    ok = ok && addSSBO(2 * blockSize * sizeof(float), SSBOName::twiddles);

    std::vector<double> twiddles(blockSize);
    double theta = (-2.0 * ShaderPreprocessor::PI / blockSize);
    for (int k = 0; k < blockSize / 2; k++)
    {
        twiddles[2 * k] = cos(theta * k);
        twiddles[2 * k + 1] = sin(theta * k);
    }

    ok = ok && fillSSBO(SSBOName::twiddles, 0, 2 * blockSize * sizeof(float), twiddles.data());

    return ok;
}

bool GPUMemory::addSSBO(const unsigned int numberOfUnits, unsigned int format, SSBOName name)
{
    unsigned int unitSizeInBytes = sizeof(float);

    if ((format & SSBOFormat::stereo) != 0) { unitSizeInBytes *= 2; }
    if ((format & SSBOFormat::doubles) != 0) { unitSizeInBytes *= 2; }
    if ((format & SSBOFormat::complex) != 0) { unitSizeInBytes *= 2; }
    if ((format & SSBOFormat::gpubuffer) != 0) { unitSizeInBytes *= blockSize; }

    return addSSBO(unitSizeInBytes * numberOfUnits, name);

}

bool GPUMemory::addSSBO(const unsigned int numBytes, SSBOName name)
{
    if (SSBOs.find(name) != SSBOs.end())
    {
        jassertfalse;
        return false;
    }
    SSBOs[name] = std::make_unique<SSBO>(numBytes, name);
    return true;
}

bool GPUMemory::bindSSBO(SSBOName name)
{
    if (SSBOs.find(name) == SSBOs.end() || SSBOs[name].get() == nullptr) { jassertfalse; return false; }
    SSBOs[name]->bind();
    return true;
}

bool GPUMemory::fillSSBO(SSBOName name, unsigned int offset, unsigned int numBytes, const void* data)
{
    if (!bindSSBO(name) || numBytes > (SSBOs[name]->getSize() - offset) || data == nullptr) { jassertfalse;  return false; }

    glBufferSubData(gl::GL_SHADER_STORAGE_BUFFER, offset, numBytes, data);
    glMemoryBarrier(GL_ALL_BARRIER_BITS);
    return true;
}

void GPUMemory::releaseResources()
{
    SSBOs.clear();
}

void GPUMemory::rebindSSBOBases() const
{
    for (auto& ssbo : SSBOs)
    {
        ssbo.second->rebindBase();
    }
}

//SSBO=====================================================
GPUMemory::SSBO::SSBO(unsigned int sz, unsigned int slot)
    : m_RendererID(0)
    , size(sz)
    , bufferBase(slot)
{
    glGenBuffers(1, &m_RendererID);
    rebindBase();

    glBufferData(
        GL_SHADER_STORAGE_BUFFER,
        size,
        nullptr,
        GL_DYNAMIC_COPY
    );

}

GPUMemory::SSBO::~SSBO()
{
    glDeleteBuffers(1, &m_RendererID);
}

void GPUMemory::SSBO::bind() const
{
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_RendererID);
}

void GPUMemory::SSBO::rebindBase() const
{
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, bufferBase, m_RendererID);
}

void GPUMemory::SSBO::unbind() const
{
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}
