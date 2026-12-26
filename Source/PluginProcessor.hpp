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

#pragma once

#include "Algorithm.hpp"
#include "ParamData.hpp"
#include "ProcessorParameters.hpp"

#include "position_data.hpp"
#include <juce_audio_processors/juce_audio_processors.h>

#include <algorithm>
#include <atomic>
#include <fstream>
#include <limits>
#include <vector>

#include <solidfuel/solidfuel.hpp>

using namespace solidfuel;

using int64 = juce::int64;

struct played_note {
    // midi note value
    int note_value;

    // ending time in hires timer ticks
    int64_t end_tick;

};

bool operator==(const played_note& lhs, const played_note& rhs);
bool operator<(const played_note& lhs, const played_note& rhs);


//============================================================================
struct schedule {
    double slot_number;
    double start;
};

bool operator==(const schedule& lhs, const schedule& rhs);
bool operator<(const schedule& lhs, const schedule& rhs);

//==============================================================================
class PluginProcessor  : public juce::AudioProcessor {

public:
    //==========================================================================
    // These are in setup.cpp
    PluginProcessor();
    ~PluginProcessor() override;

    juce::AudioProcessor::BusesProperties getDefaultProperties();

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void reset() override { stop_all_notes_ = true; }


    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlock (juce::AudioBuffer<double>&, juce::MidiBuffer&) override;

    void processMidi(int sample_count, int64 tick_count, juce::MidiBuffer&);

    //==========================================================================

    //==========================================================================
    // These are in setup.cpp

    bool isBusesLayoutSupported (const BusesLayout&) const override { return true; }

    const juce::String getName() const override {return JucePlugin_Name;}

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    // depends on the host we are in
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}


    //==========================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

private:


    ProcessorParameters parameters_;

    //==========================================================================


    // Used to set other things based on the Host
    juce::PluginHostType host_type;

    // Sample rate
    double sample_rate_;

    position_data pd;

    // Set of notes we can choose from if we need
    // to schedule something.
    NoteSet incoming_notes_;

    // Has incoming_notes_ changed since the last
    // time we called the note picking algoirthm ?
    bool notes_changed_ = false;

    // Notes we have sent the note-on for but need to wait
    // to send the note-off
    juce::Array<played_note> active_notes_;

    // The next block ends all active notes and forgets the incoming ones.
    std::atomic<bool> stop_all_notes_{false};

    // Used within a block only, kept so that they don't allocate every time.
    juce::MidiBuffer new_buffer_;
    juce::Array<played_note> new_notes_;

    // Samples since the start. The end of a note is computed from it.
    int64 sample_clock_ = 0;
    int64 get_ticks() const;

    // Notes we are waiting to send the note-on for.
    // A juce::Array gives back storage when something is removed.
    std::vector<schedule> scheduled_notes_;


    void update_algorithm(int new_algo);
    RandomAlgorithm random_algorithm_{&parameters_.random_parameters};
    LinearAlgorithm linear_algorithm_{&parameters_.linear_parameters};
    SpiralAlgorithm spiral_algorithm_{&parameters_.spiral_parameters};
    AlgorithmBase *algo_obj_ = nullptr;

    // Positions are negative while the host counts in.
    static constexpr double no_position = std::numeric_limits<double>::lowest();
    double last_scheduled_slot_number_ = no_position;

    bool last_play_state_ = false;

    double getSpeedFactor(double bpm, 
        const juce::AudioPlayHead::TimeSignature &time_sig);
    double getGate(double slot);

    // position when processBlock was last called.
    // Used to detect looping.
    double last_position_ = no_position;

    double fake_clock_sample_count_ = 0;

    void update_position_data(int64 tick_count);
    std::optional<juce::MidiMessage>maybe_play_note(double for_slot,
        double start_pos);

    void schedule_note(double current_pos, double slot_number, 
        bool can_advance);

    void reset_data(bool clear_incoming = true);

    void set_algorithm(int algo);
    void parseCurrentXml(const juce::XmlElement * elem);
    void parseOriginalXml(const juce::XmlElement * elem);

#if !SOLIDARP_HEADLESS
    juce::SharedResourcePointer<juce::TooltipWindow> tooltipWindow;
#endif

    ValueListener publish_listener_;

public:
    ProcessorParameters* getParameters() { return &parameters_; }

    //==========================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
