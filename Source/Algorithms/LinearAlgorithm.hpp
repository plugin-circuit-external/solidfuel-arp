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

#include "AlgoBase.hpp"
#include "../AlgorithmParameters.hpp"

#include "../Starp.hpp"



class LinearAlgorithm : public AlgorithmBase {

private: 
    LinearParameters * p_;

    int direction = LinearParameters::Direction::Up;
    bool zigzag = false;
    bool restart = false;

    int clock = -1;

    int last_slot = 0;


    void update_parameters() {
        DBGLOG("LinearAlgorithm::update_parameters called")
        direction = p_->live_direction;
        zigzag = p_->live_zigzag;
        restart = p_->live_restart;
    }

public :
    LinearAlgorithm(LinearParameters * p) : p_{p} {
        update_parameters();
    }

    Algorithm get_algo() const override { return Algorithm::Linear; }

    int getNextNote(double slot, const NoteSet &notes, bool notes_changed) override {

        DBGLOG("Linear GETNEXTNOTE called slot = ", int(slot), " changed = ", notes_changed)

        update_parameters();

        auto note_count = notes.size();

        if (note_count == 0) {
            return -1;
        } else if (note_count == 1) {
            return notes[0];
        }

        if (notes_changed) {
            clock = 0;
        } else {
            // This is to make up for the fact that if
            // the probability function decides to not play
            // a note in slot, we won't get called. But we want
            // the clock to 'tick' in time with the slot even
            // if we don't choose a note.
            clock += int(slot) - last_slot;
        }
        last_slot = int(slot);

        clock = restart ? clock : int(slot);

        DBGLOG("   GNN notes = ", note_count," clock = ", clock, " restart = ", restart);


        int index = 0;

        if (zigzag) {
            // -2 because we don't want to repeat the top and bottom.
            auto cycle_length = 2 * note_count - 2;

            index = wrapped(clock, cycle_length);
            DBGLOG("   GNN zigzag cl = ", cycle_length, " index1 = ", index )
            auto correction = ((index - (note_count-1))*2);
            auto condition = index >= note_count;
            index -= condition * correction;
            DBGLOG("   GNN zigzag" , " corr = ", correction, " cond = ", condition, " index = ", index)

        } else {
            index = wrapped(clock, note_count);
        }

        if (direction == LinearParameters::Direction::Down) {
            index = note_count - 1 - index;
        }

        return notes[index];
    }
};
