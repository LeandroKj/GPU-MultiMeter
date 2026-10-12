#pragma once
#include <JuceHeader.h>

#include "Utilities.h"

#include "ShaderPreprocessor.h"

//Sono solo un aiuto questi
enum SSBOFormat : unsigned int
{
	stereo	= 1u << 0u,
	doubles	= 1u << 1u,
	complex	= 1u << 2u,
	buffer	= 1u << 3u
};

class GPUMemory
{
public:

    GPUMemory() = default;

    bool addSSBO(const unsigned int numberOfUnits, unsigned int format, SSBOName name);
    bool bindSSBO(SSBOName type);
    void releaseResources();
    bool ok();

private:
	class SSBO
	{
	private:
		unsigned int m_RendererID;
		unsigned int size;
	public:
		SSBO(unsigned int sz, unsigned int slot);
		~SSBO();

		void bind() const;
		void bindBase(unsigned int slot) const;
		void unbind() const;

		inline unsigned int getSize() const { return size; }

		JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SSBO);
	};

    std::unordered_map<SSBOName, std::unique_ptr<SSBO>> SSBOs;
    bool initialized = true;


    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GPUMemory);
};