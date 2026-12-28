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
#include "modules/minigame/SubmarineShip.h"

namespace VGears{

    namespace{

        const double TWO_PI = 6.283185307179586;
        /** The angles have 4096 to the turn and the sines are 4096 for 1. */
        const int TURN = 4096;
        const char* const NAMES[] = {
            "gear_max", "gear_min", "depth_step", "depth_limit", "pitch_step", "yaw_step", "pitch_limit", "yaw_limit",
            "yaw_wrap", "control_limit", "pitch_recovery", "world_limit", "floor_shift", "surface", "speed_factor", "speed_shift",
            "start_x", "start_depth", "start_z", "start_pitch", "start_yaw", "start_roll"
        };

        int Sin(const int angle){return static_cast<int>(std::lround(std::sin(angle * TWO_PI / TURN) * 4096.0));}

        int Cos(const int angle){return static_cast<int>(std::lround(std::cos(angle * TWO_PI / TURN) * 4096.0));}

        /** A control goes up or down by one each frame the arrows ask, and goes back to 0 by one when they don't. */
        void Ramp(int& control, const bool more, const bool less, const int limit){
            if (more) ++ control;
            else if (less) -- control;
            else if (control > 0) -- control;
            else if (control < 0) ++ control;
            control = std::max(-limit, std::min(limit, control));
        }
    }

    bool SubmarineShip::SetUp(const Settings& settings){
        ready_ = false;
        settings_ = settings;
        for (const char* name : NAMES) if (settings_.constants.count(name) == 0) return false;
        if (settings_.speeds.size() < 19) return false;
        for (const auto& table : settings_.responses) if (table.size() < 33) return false;
        // The speeds are scaled as the setup of the ship does (0x78fd76): the factor of the record times the speed, shifted.
        const int mask = (1 << Constant("speed_shift")) - 1;
        for (int& speed : settings_.speeds){
            const int product = Constant("speed_factor") * speed;
            speed = (product + (product < 0 ? mask : 0)) >> Constant("speed_shift");
        }
        ready_ = true;
        return true;
    }

    void SubmarineShip::StartAtRecord(){
        // The record has the position in cells of 64 units.
        Start(static_cast<float>(Constant("start_x") * 64), static_cast<float>(Constant("start_depth") * 64), static_cast<float>(Constant("start_z") * 64));
        angles_ = {Constant("start_pitch"), Constant("start_yaw"), Constant("start_roll")};
    }

    int SubmarineShip::Constant(const std::string& name) const{
        const auto found = settings_.constants.find(name);
        return found == settings_.constants.end() ? 0 : found->second;
    }

    void SubmarineShip::Start(const float x, const float depth, const float z){
        position_ = {static_cast<int>(x * 4096), static_cast<int>(depth * 4096), static_cast<int>(z * 4096)};
        angles_ = {0, 0, 0};
        controls_ = {0, 0, 0};
        gear_ = 9;
        speed_ = 0;
        blocked_ = false;
        cell_floor_ = 0;
    }

    std::array<int, 2> SubmarineShip::Cell(const int x, const int z){
        // 0x78f41b: the columns go with x, the rows against z.
        const int column = std::max(0, std::min(CELLS - 1, ((x >> 12) + 0x800) >> 6));
        const int row = std::max(0, std::min(CELLS - 1, (0x800 - (z >> 12)) >> 6));
        return {column, row};
    }

    void SubmarineShip::Step(const uint16_t held, const Floor& floor){
        if (!ready_) return;
        Control(held, floor);
        Move(floor);
    }

    void SubmarineShip::Control(const uint16_t held, const Floor& floor){
        const int shift = Constant("floor_shift");
        // The gear: a frame with the button is a gear; at the ends it is the extra speed (0x78e754).
        int gear = gear_;
        if ((held & TRIANGLE) != 0) ++ gear;
        if ((held & CROSS) != 0) -- gear;
        gear = std::max(Constant("gear_min"), std::min(Constant("gear_max"), gear));
        if ((held & TRIANGLE) != 0 && gear == Constant("gear_max")) ++ gear;
        if ((held & CROSS) != 0 && gear == Constant("gear_min")) -- gear;
        gear_ = gear;
        speed_ = settings_.speeds[static_cast<size_t>(gear_)];
        // The depth (0x78e825): L1 goes up and L2 down, above the floor of the cell where the ship is.
        int depth = position_[1];
        if ((held & L1) != 0) depth -= Constant("depth_step");
        if ((held & L2) != 0) depth += Constant("depth_step");
        depth = std::max(depth, Constant("surface"));
        depth = std::min(depth, Constant("depth_limit"));
        const std::array<int, 2> cell = Cell(position_[0], position_[2]);
        if (depth < (floor(cell[0], cell[1]) << shift) * 4096) position_[1] = depth;
        // The angles (0x78e8a7).
        int pitch = angles_[0];
        int yaw = angles_[1];
        if ((held & UP) != 0) pitch -= Constant("pitch_step");
        if ((held & DOWN) != 0) pitch += Constant("pitch_step");
        if ((held & RIGHT) != 0) yaw += Constant("yaw_step");
        if ((held & LEFT) != 0) yaw -= Constant("yaw_step");
        pitch = std::max(-Constant("pitch_limit"), std::min(Constant("pitch_limit"), pitch));
        if (yaw > Constant("yaw_limit")) yaw -= Constant("yaw_wrap");
        if (yaw < -Constant("yaw_limit")) yaw += Constant("yaw_wrap");
        angles_[0] = pitch;
        angles_[1] = yaw;
        // What the arrows ask, from which the roll goes (0x78ecaa).
        const int limit = -Constant("control_limit");
        // Without the tilt of the view, or at the gear 9, the arrows are cleared (0x78ecc1).
        const uint16_t arrows = tilting_ && gear_ != 9 ? held : static_cast<uint16_t>(held & 0x0fff);
        Ramp(controls_[0], (arrows & UP) != 0, (arrows & DOWN) != 0, limit);
        if ((arrows & RIGHT) != 0){
            -- controls_[1];
            ++ controls_[2];
        }
        else if ((arrows & LEFT) != 0){
            ++ controls_[1];
            -- controls_[2];
        }
        else{
            if (controls_[1] > 0) -- controls_[1];
            else if (controls_[1] < 0) ++ controls_[1];
            if (controls_[2] > 0) -- controls_[2];
            else if (controls_[2] < 0) ++ controls_[2];
        }
        for (int i = 1; i < 3; ++ i) controls_[i] = std::max(-limit, std::min(limit, controls_[i]));
        angles_[2] = settings_.responses[3][static_cast<size_t>(controls_[2] + 16)];
    }

    std::array<int, 3> SubmarineShip::GetTilt() const{
        if (!ready_) return {0, 0, 0};
        std::array<int, 3> tilt{};
        for (size_t i = 0; i < 3; ++ i) tilt[i] = settings_.responses[i][static_cast<size_t>(controls_[i] + 16)];
        return tilt;
    }

    void SubmarineShip::Move(const Floor& floor){
        nudge_ = 0;
        snapped_ = false;
        const int shift = Constant("floor_shift");
        // The direction from the angles (0x78fb19).
        const int pitch_sin = Sin(angles_[0]);
        const int pitch_cos = Cos(angles_[0]);
        const int yaw_sin = Sin(angles_[1]);
        const int yaw_cos = Cos(angles_[1]);
        const std::array<int, 3> direction = {(pitch_cos * yaw_sin) >> 12, -pitch_sin, (pitch_cos * yaw_cos) >> 12};
        const int speed = speed_;
        const std::array<int, 3> next = {
            position_[0] + ((direction[0] * speed) >> 12), position_[1] + ((direction[1] * speed) >> 12),
            position_[2] + ((direction[2] * speed) >> 12)
        };
        blocked_ = false;
        const int limit = Constant("world_limit");
        if (next[0] < -limit || next[0] > limit || next[2] < -limit || next[2] > limit){
            blocked_ = true;
            return;
        }
        const std::array<int, 2> cell = Cell(next[0], next[2]);
        cell_floor_ = (floor(cell[0], cell[1]) << shift) * 4096;
        const int surface = Constant("surface");
        if (next[1] >= cell_floor_){
            // The floor: a ship that dives lifts its nose, and does not move.
            const int recovery = Constant("pitch_recovery");
            if (angles_[0] < 0){
                snapped_ = angles_[0] > -recovery;
                nudge_ = snapped_ ? 0 : recovery;
                angles_[0] = snapped_ ? 0 : angles_[0] + recovery;
            }
            blocked_ = true;
        }
        else if (next[1] < surface){
            // The surface: the ship goes on along it, with its nose down.
            const int recovery = Constant("pitch_recovery");
            if (angles_[0] > 0){
                snapped_ = angles_[0] < recovery;
                nudge_ = snapped_ ? 0 : -recovery;
                angles_[0] = snapped_ ? 0 : angles_[0] - recovery;
            }
            position_ = {next[0], surface, next[2]};
        }
        else position_ = next;
    }
}
