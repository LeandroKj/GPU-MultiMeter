#pragma once
#include <JuceHeader.h>

namespace Parameters
{
    static const String nameThresh = "THRESH";

    static const float defaultThresh = -1.0f; //dB

    static AudioProcessorValueTreeState::ParameterLayout createrParameterLayout()
    {
        std::vector<std::unique_ptr<RangedAudioParameter>> params;

        int id = 1;

        params.push_back(std::make_unique<AudioParameterFloat>(ParameterID(nameThresh,id++), "Threshold(dB)", -48.0f, 0.0f, -1.0f));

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
