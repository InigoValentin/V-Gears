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

#pragma once

#include <array>
#include <map>
#include <string>

namespace VGears{

    /**
     * What shakes the screen of the submarine minigame when the ship is hit (the function at 0x78935e of ff7.exe).
     *
     * A hit adds to an amplitude that goes down by a number each frame; two phases turn at their own speeds, and the
     * offset of the screen, in pixels of a screen of 640 by 480, is the amplitude times the sine of each phase, scaled
     * down. A shot that hits adds one step, a mine adds a few, and the ship that is destroyed adds two and makes the
     * amplitude go down more slowly.
     */
    class SubmarineShake{

        public:

            /**
             * Gives the shake the numbers that the installer read (the constants of the ship).
             *
             * @return False if some are missing.
             */
            bool SetUp(const std::map<std::string, int>& constants);

            /** Stops the shake. */
            void Reset();

            /** The ship is hit: the amplitude goes up by the step of a shot times this (1 for a shot). */
            void Hit(const int times = 1);

            /** The ship is a wreck (0x774b49): a shake of its own, that goes down slowly. */
            void Destroyed();

            /** One frame (1/30 of a second): the phases turn, the offset is set, the amplitude goes down. */
            void Step();

            /** What the screen moves, in pixels of a screen of 640 by 480: right and down. */
            const std::array<int, 2>& GetOffset() const{return offset_;}

            /** The amplitude. */
            int GetAmplitude() const{return amplitude_;}

            /** How many times a mine hits as much as a shot. */
            int GetMine() const{return mine_;}

        private:

            bool ready_ = false;
            int increment_ = 0;
            int mine_ = 0;
            int destroyed_ = 0;
            int decay_ = 0;
            int destroyed_decay_ = 0;
            int step_x_ = 0;
            int step_y_ = 0;
            int shift_ = 0;
            int amplitude_ = 0;
            int phase_x_ = 0;
            int phase_y_ = 0;
            int current_decay_ = 0;
            std::array<int, 2> offset_{};
    };
}
