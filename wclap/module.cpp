/*
    solidArp as module.wasm: the original's processor, wrapped by the kit's plugin.cpp. SOLIDARP_HEADLESS leaves out the editor,
    which is ui.wasm (editor.cpp).
*/

#include "PluginProcessor.hpp"

#include <wclap_juce/plugin.h>

#include <clap/plugin-features.h>

const wclap_juce::PluginInfo& wclap_juce::getPluginInfo()
{
    static const char* const features[] = { CLAP_PLUGIN_FEATURE_NOTE_EFFECT, nullptr };

    static const PluginInfo info {
        "com.solidfuel.solidarp", // the original has no CLAP id
        "solidArp",
        "SolidFuel",
        "https://github.com/SolidFuel/Arp",
        JucePlugin_VersionString,
        "Random arpeggiator that plays the same pattern every time",
        features,
        "/ui/index.html",
        620,
        545
    };

    return info;
}
