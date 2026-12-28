/*
 * Copyright (C) 2026 The V-Gears Team
 *
 * This file is part of V-Gears
 *
 * V-Gears is free software: you can redistribute it and/or modify it under
 * terms of the GNU General Public License as published by the Free Software
 * Foundation, version 3.0 (GPLv3) of the License.
 *
 * V-Gears is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#include <algorithm>
#include <cmath>
#include "modules/minigame/SubmarineShake.h"

namespace VGears{

    namespace{

        const char* const NAMES[] = {
            "shake", "shake_mine", "shake_end", "shake_decay", "shake_end_decay", "shake_step_x", "shake_step_y", "shake_shift"
        };

        /** The sine of an angle of 1/4096 of a turn, with 4096 for 1. */
        int Sin(const int angle){return static_cast<int>(std::lround(std::sin(angle * 2.0 * M_PI / 4096.0) * 4096.0));}

        /** The amplitude times the sine, scaled down (0x7893f3 to 0x789414). */
        int Scale(const int amplitude, const int phase, const int shift){
            const int value = amplitude * Sin(phase);
            // The division by 4096 goes towards zero, the shift that follows does not.
            return ((value + ((value >> 31) & 0xfff)) >> 12) >> shift;
        }
    }

    bool SubmarineShake::SetUp(const std::map<std::string, int>& constants){
        ready_ = true;
        for (const char* name : NAMES) if (constants.count(name) == 0) ready_ = false;
        if (!ready_) return false;
        increment_ = constants.at("shake");
        mine_ = constants.at("shake_mine");
        destroyed_ = constants.at("shake_end");
        decay_ = constants.at("shake_decay");
        destroyed_decay_ = constants.at("shake_end_decay");
        step_x_ = constants.at("shake_step_x");
        step_y_ = constants.at("shake_step_y");
        shift_ = constants.at("shake_shift");
        Reset();
        return true;
    }

    void SubmarineShake::Reset(){
        amplitude_ = 0;
        phase_x_ = 0;
        phase_y_ = 0;
        current_decay_ = decay_;
        offset_ = {0, 0};
    }

    void SubmarineShake::Hit(const int times){
        if (ready_) amplitude_ += increment_ * times;
    }

    void SubmarineShake::Destroyed(){
        if (!ready_) return;
        amplitude_ += increment_ * destroyed_;
        current_decay_ = destroyed_decay_;
    }

    void SubmarineShake::Step(){
        if (!ready_) return;
        phase_x_ = (phase_x_ + step_x_) & 0xfff;
        phase_y_ = (phase_y_ + step_y_) & 0xfff;
        offset_ = {Scale(amplitude_, phase_x_, shift_), Scale(amplitude_, phase_y_, shift_)};
        amplitude_ = std::max(0, amplitude_ + current_decay_);
    }
}
