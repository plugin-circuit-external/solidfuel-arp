/****
 * solidArp - Stable Random Arpeggiator Plugin 
 * Copyright (C) 2023 Solid Fuel
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the 
 * Free Software Foundation, either version 3 of the License, or (at your 
 * option) any later version. This program is distributed in the hope that it 
 * will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty
 * of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the LICENSE file
 * in the root directory.
 ****/

#include "../PluginProcessor.hpp"
#if !SOLIDARP_HEADLESS
#include "../PluginEditor.hpp"
#endif
#include "../Starp.hpp"

#include "version.hpp"

#if SF_DEBUG
    std::unique_ptr<juce::FileLogger> dbgout = 
        std::unique_ptr<juce::FileLogger>(juce::FileLogger::createDateStampedLogger("SolidFuel/Arp", "ArpLogFile", ".txt", "---- " + PLUGIN_VERSION + " (" + GIT_HASH +")"));
#endif


PluginProcessor::PluginProcessor() : /* juce::AudioProcessor(getDefaultProperties()), */
        parameters_(*this) {



    publish_listener_.onChange = [this](juce::Value &) { parameters_.publish(); };
    for (auto *value : { &parameters_.algorithm_index,
            &parameters_.random_parameters.seed_value, &parameters_.random_parameters.replace,
            &parameters_.linear_parameters.direction, &parameters_.linear_parameters.zigzag,
            &parameters_.linear_parameters.restart,
            &parameters_.spiral_parameters.direction, &parameters_.spiral_parameters.start_position }) {
        value->addListener(&publish_listener_);
    }
    parameters_.publish();

    DBGLOG("Finished Processor Constructor")

}

PluginProcessor::~PluginProcessor() {

    DBGLOG("PluginProcessor destructor called")
}

bool PluginProcessor::isMidiEffect() const {
    return host_type.isReaper();
}

juce::AudioProcessor::BusesProperties PluginProcessor::getDefaultProperties() {
    auto retval = BusesProperties();

     if (! host_type.isReaper()) {
        // Unless we are on reaper, act as if we are a synth.
        retval =  retval.withOutput("Output", juce::AudioChannelSet::stereo(), true);
     }
    
    return retval;
}


juce::AudioProcessorEditor* PluginProcessor::createEditor() {

    DBGLOG("------- Setting Up Editor -----------");
#if SOLIDARP_HEADLESS
    return nullptr;
#else
    return new PluginEditor (*this);
#endif
}


//============================================================================
// Serialize Parameters for the host to save for us.
//

constexpr int CURRENT_STATE_VERSION = 2;
const juce::String XML_TOP_TAG = "Starp-Preset";

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData) {

    DBGLOG("GET STATE called");

    auto xml = std::make_unique<juce::XmlElement>(XML_TOP_TAG);
    xml->setAttribute("version", CURRENT_STATE_VERSION);

    DBGLOG("  Created Top")

    //--------------------------------------
    auto state = parameters_.apvts->copyState();
    auto apvts_xml =state.createXml();
    // createXml gives back a unqiue_ptr. So we need to unwrap it.
    xml->addChildElement(apvts_xml.release());
    DBGLOG("  Wrote ValueTree")

    //--------------------------------------
    xml->setAttribute("key", juce::String{parameters_.get_random_seed()});
    xml->setAttribute("algorithm", parameters_.get_algo_index());
    DBGLOG("  Wrote attributes")

    //--------------------------------------
    auto *child = xml->createNewChildElement("RandomParameters");
    child->setAttribute("replace", parameters_.random_parameters.get_replace());
    DBGLOG("  Wrote RandomParameters")

    //--------------------------------------
    child = xml->createNewChildElement("LinearParameters");
    child->setAttribute("direction", parameters_.linear_parameters.get_direction());
    child->setAttribute("zigzag", parameters_.linear_parameters.get_zigzag());
    child->setAttribute("restart", parameters_.linear_parameters.get_restart());
    DBGLOG("  Wrote LinearParameters")

    //--------------------------------------
    child = xml->createNewChildElement("SpiralParameters");
    child->setAttribute("direction", parameters_.spiral_parameters.get_direction());
    child->setAttribute("start_position", parameters_.spiral_parameters.get_start_position());
    DBGLOG("  Wrote SpiralParameters")

    //--------------------------------------
    DBGLOG("XML out =", xml->toString());
    copyXmlToBinary(*xml, destData);
    DBGLOG("  Done")

}

//============================================================================
// Translates the deprecated algorithms. Anything unknown becomes Random.
void PluginProcessor::set_algorithm(int algo) {
    if (algo == Algorithm::AlgUp || algo == Algorithm::AlgDown) {
        parameters_.linear_parameters.direction = algo == Algorithm::AlgUp ?
            LinearParameters::Direction::Up : LinearParameters::Direction::Down;
        parameters_.linear_parameters.zigzag = false;
        algo = Algorithm::Linear;
    } else if (algo != Algorithm::Linear && algo != Algorithm::Spiral) {
        algo = Algorithm::Random;
    }
    parameters_.algorithm_index = algo;
}

//============================================================================
void PluginProcessor::parseCurrentXml(const juce::XmlElement * elem) {

    DBGLOG("PluginProcessor::parseCurrentXml called")

    auto *child = elem->getChildByName(parameters_.apvts->state.getType());
    if (child) {
        parameters_.apvts->replaceState(juce::ValueTree::fromXml(*child));
    }

    DBGLOG(" -- apvts  done")

    child = elem->getChildByName("LinearParameters");
    if (child) {
        parameters_.linear_parameters.direction = 
            juce::jlimit<int>(LinearParameters::Direction::Up, LinearParameters::Direction::Down,
                child->getIntAttribute("direction", LinearParameters::Direction::Up));
        parameters_.linear_parameters.zigzag = 
            child->getBoolAttribute("zigzag", false);
        parameters_.linear_parameters.restart = 
            child->getBoolAttribute("restart", false);
    }

    DBGLOG(" -- linear done")

    child = elem->getChildByName("SpiralParameters");
    if (child) {
        parameters_.spiral_parameters.direction = 
            juce::jlimit<int>(SpiralParameters::Direction::In, SpiralParameters::Direction::OutIn,
                child->getIntAttribute("direction", SpiralParameters::Direction::In));
        parameters_.spiral_parameters.start_position = 
            juce::jlimit<int>(SpiralParameters::StartPosition::Bottom, SpiralParameters::StartPosition::Top,
                child->getIntAttribute("start_position", SpiralParameters::StartPosition::Top));
    }

    DBGLOG(" -- spiral done")

    child = elem->getChildByName("RandomParameters");
    if (child) {
        parameters_.random_parameters.replace = 
            child->getBoolAttribute("replace", false);
    }

    DBGLOG(" -- random done")

    // These 2 for historical reasons reside on the main tag.
    parameters_.random_parameters.seed_value = 
        elem->getStringAttribute("key", juce::String{parameters_.get_random_seed()})
            .getLargeIntValue();
    set_algorithm(elem->getIntAttribute("algorithm", Algorithm::Random));

    DBGLOG(" -- others done")


}

//============================================================================
void PluginProcessor::parseOriginalXml(const juce::XmlElement * xml) {

        DBGLOG("PluginProcessor::parseOriginalXml called")

        if (xml->hasTagName(parameters_.apvts->state.getType())) {
            parameters_.apvts->replaceState(juce::ValueTree::fromXml(*xml));

            auto child = xml->getChildByName("LinearParameters");
            if (child) {
                parameters_.linear_parameters.direction = 
                    child->getIntAttribute("direction", LinearParameters::Direction::Up);
                parameters_.linear_parameters.zigzag = 
                    child->getBoolAttribute("zigzag", false);
            }

            parameters_.random_parameters.seed_value = 
                xml->getStringAttribute("key", juce::String{parameters_.get_random_seed()})
                        .getLargeIntValue();
            
            set_algorithm(xml->getIntAttribute("algorithm", Algorithm::Random));
            DBGLOG("   final algo = ", parameters_.get_algo_index())
        }
}

//============================================================================
// Read Serialize Parameters from the host and set our state.
//
void PluginProcessor::setStateInformation (const void* data, int sizeInBytes) {
    DBGLOG("SET STATE called");

    auto xml = getXmlFromBinary(data, sizeInBytes);

    if (xml) {
        DBGLOG("XML in =", xml->toString());

        if (xml->hasTagName(XML_TOP_TAG)) {
            int version = xml->getIntAttribute("version");
            if (version == CURRENT_STATE_VERSION) {
                parseCurrentXml(xml.get());
            } else {
                jassert(false);
            }

        } else {
            parseOriginalXml(xml.get());
        }
        parameters_.publish();

    }  else {
        DBGLOG("   NO XML decoded")
    }
}

//============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
