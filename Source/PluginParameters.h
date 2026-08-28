#pragma once
#include <JuceHeader.h>

namespace Parameters
{
    //Names
    
    //Defaults

    static AudioProcessorValueTreeState::ParameterLayout createrParameterLayout()
    {
        std::vector<std::unique_ptr<RangedAudioParameter>> params;

        int id = 1;

        //Parameters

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
