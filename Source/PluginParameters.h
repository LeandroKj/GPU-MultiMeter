#pragma once
#include <JuceHeader.h>

#include "ShaderPreprocessor.h"

namespace Parameters
{
    constexpr unsigned int LOG2_GPU_BUFFER_SIZE = 10u;

    constexpr unsigned int GRID_WIDTH =     25 * ShaderPreprocessor::GPU_WARP;
    constexpr unsigned int GRID_HEIGHT =    25 * ShaderPreprocessor::GPU_WARP;

    constexpr float FPS = 60.0f;

    const Colour BACKGROUNDCOLOR = Colours::aqua;
    const Colour BASECOLOR = Colour::fromRGBA(0, 173, 118, 255);

    static const String nameRT = "RT";
    static const String nameRDK = "RDK";
    static const String nameRDF = "RDF";
    static const String nameRDSpeed = "RDSPEED";
    static const String nameSpectrogramShown = "SPECTROGRAMSHOWN";

    static const float defaultRT = 0.25f;
    static const float defaultRDK = 0.03216f;
    static const float defaultRDF = 0.00300f;
    static const float defaultRDSpeed = 0.5f;
    static const unsigned int maxRDIterationsPerTick = 40;
    static const unsigned int minRDIterationsPerTick = 5;
    static const bool defaultSpectrogramShown = false;

    static AudioProcessorValueTreeState::ParameterLayout createrParameterLayout()
    {
        std::vector<std::unique_ptr<RangedAudioParameter>> params;

        int id = 1;

        params.push_back(std::make_unique<AudioParameterFloat>(ParameterID(nameRT, id++), "Release Time (s)", 0.1f, 0.7f, defaultRT));
        params.push_back(std::make_unique<AudioParameterFloat>(ParameterID(nameRDK, id++), "RD simulation k", NormalisableRange<float>(0.014f, 0.065f, 0.0f), defaultRDK));
        params.push_back(std::make_unique<AudioParameterFloat>(ParameterID(nameRDF, id++), "RD simulation f", NormalisableRange<float>(0.002f, 0.12f, 0.0f, 0.3f), defaultRDF));
        params.push_back(std::make_unique<AudioParameterFloat>(ParameterID(nameRDSpeed, id++), "RD simulation speed", NormalisableRange<float>(0.0f, 1.0f, 0.0f), defaultRDSpeed));
        params.push_back(std::make_unique<AudioParameterBool>(ParameterID(nameSpectrogramShown, id++), "Spectrogram shown", defaultSpectrogramShown));

        return {params.begin(), params.end()};

    }

    static void addListenerToAllParameters(AudioProcessorValueTreeState& valueTreeState, AudioProcessorValueTreeState::Listener* listener)
    {
        std::unique_ptr<XmlElement> xml(valueTreeState.copyState().createXml());

        for (auto* element : xml->getChildWithTagNameIterator("PARAM")) {
        
            const String& id = element->getStringAttribute("id");
            valueTreeState.addParameterListener(id, listener);
        
        }
    }

    static void removeListenerToAllParameters(AudioProcessorValueTreeState& valueTreeState, AudioProcessorValueTreeState::Listener* listener)
    {
        std::unique_ptr<XmlElement> xml(valueTreeState.copyState().createXml());

        for (auto* element : xml->getChildWithTagNameIterator("PARAM")) {
        
            const String& id = element->getStringAttribute("id");
            valueTreeState.removeParameterListener(id, listener);
        
        }
    }
}
