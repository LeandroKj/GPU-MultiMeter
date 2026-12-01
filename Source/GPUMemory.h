#pragma once
#include <JuceHeader.h>

#include "ShaderPreprocessor.h"

typedef ShaderPreprocessor::SSBOName SSBOName;

//Sono solo un aiuto questi
enum SSBOFormat : unsigned int
{
	stereo	= 1u << 0u,
	doubles	= 1u << 1u,
	complex	= 1u << 2u,
	gpubuffer	= 1u << 3u
};

class GPUMemory
{
public:

    GPUMemory() = default;

	bool initialize(unsigned int blocksize, unsigned int numberOfFeatures, unsigned int numberOfStereoBuffers);

    bool bindSSBO(SSBOName name);
    bool addSSBO(const unsigned int numberOfUnits, unsigned int format, SSBOName name);
	bool fillSSBO(SSBOName name, unsigned int offset, unsigned int numBytes, const void* data);

    void releaseResources();

	void rebindSSBOBases() const;

private:

    bool addSSBO(const unsigned int numBytes, SSBOName name);

	class SSBO
	{

	public:
		SSBO(unsigned int sz, unsigned int slot);
		~SSBO();

		void bind() const;
		void rebindBase() const;
		void unbind() const;

		inline unsigned int getSize() const { return size; }

	private:
		unsigned int m_RendererID;
		unsigned int bufferBase;
		unsigned int size;

		JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SSBO);
	};

    std::unordered_map<SSBOName, std::unique_ptr<SSBO>> SSBOs;

	unsigned int blockSize = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GPUMemory);
};