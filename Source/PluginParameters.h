/*
  ==============================================================================

    PluginParameters.h
    Created: 10 Apr 2026 12:21:12pm
    Author:  leandro

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>

namespace Parameters
{
    static const String nameLevel = "LEVEL";
    static const String namePan = "PAN";
    static const String nameMute = "MUTE";

    static const float defaultLevel = 0.0f; //dB
    static const float defaultPan = 0.0f; //[-1, 1]
    static const float defaultMute = false;

    static AudioProcessorValueTreeState::ParameterLayout createrParameterLayout()
    {
        std::vector<std::unique_ptr<RangedAudioParameter>> params;

        int id = 1;


        params.push_back(std::make_unique<AudioParameterFloat>(ParameterID(nameLevel,id++), "Level(dB)", -48.0f, 12.0f, 0.0f));
        params.push_back(std::make_unique<AudioParameterFloat>(ParameterID(namePan, id++), "Pan", -1.0f, 1.0f, 0.0f));
        params.push_back(std::make_unique < AudioParameterBool>(ParameterID(nameMute, id++), "Mute Ch", false));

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
