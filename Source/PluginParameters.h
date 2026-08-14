#pragma once
#include <JuceHeader.h>

namespace Parameters
{
    static const String nameThresh = "THRESH";
    static const String nameReleaseTime = "RT";
    static const String namePeakReleaseTime = "PRT";
    static const String nameResonance = "RES";
    static const String nameCutoffFreq = "CUTOFF";

    static const float defaultThresh = -1.0f; //dB
    static const float defaultReleaseTime = 250.0f; //ms
    static const float defaultPeakReleaseTime = 250.0f; //ms
    static const float defaultResonance = 1.0f / sqrt(2.0f);
    static const float defaultCutoffFreq = 1000.0f; //Hz

    static AudioProcessorValueTreeState::ParameterLayout createrParameterLayout()
    {
        std::vector<std::unique_ptr<RangedAudioParameter>> params;

        int id = 1;

        params.push_back(std::make_unique<AudioParameterFloat>(ParameterID(nameThresh,id++), "Threshold(dB)", -48.0f, 0.0f, -1.0f));
        params.push_back(std::make_unique<AudioParameterFloat>(ParameterID(nameReleaseTime,id++), "Release Time (ms)", 150.0f, 1000.0f, 250.0f));
        params.push_back(std::make_unique<AudioParameterFloat>(ParameterID(namePeakReleaseTime, id++), "Peak Release Time (ms)", 150.0f, 1000.0f, 250.0f));
        params.push_back(std::make_unique<AudioParameterFloat>(ParameterID(nameResonance, id++), "Resonance", 0.1f, 50.0f, 1.0f / sqrt(2.0f)));
        params.push_back(std::make_unique<AudioParameterFloat>(ParameterID(nameCutoffFreq, id++), "Cutoff Frequency (Hz)"
            , NormalisableRange<float>(1.0f, 20000.0f, 5.0f, 0.2f), 1000.0f));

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
}
