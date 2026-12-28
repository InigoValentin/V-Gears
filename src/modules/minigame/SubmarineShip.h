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
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace VGears{

    /**
     * The ship that the player drives in the submarine minigame: the control (0x78e730 of ff7.exe) and the
     * movement (0x78f376) of one frame, with the numbers that the installer reads from the executable.
     *
     * The position is in 1/4096 of a unit of the models (a cell of the map is 64 units), the angles in 1/4096 of a
     * turn, and the depth grows downwards, as in the game. The mines, the enemies and the weapons are not here yet.
     */
    class SubmarineShip{

        public:

            /** The bits of the buttons, as the game keeps them. */
            enum Button : uint16_t{
                L2 = 0x1, R2 = 0x2, L1 = 0x4, R1 = 0x8, TRIANGLE = 0x10, CIRCLE = 0x20, CROSS = 0x40, SQUARE = 0x80,
                UP = 0x1000, RIGHT = 0x2000, DOWN = 0x4000, LEFT = 0x8000
            };

            /** What the installer read: Ship of SubmarineExe. */
            struct Settings{
                std::vector<int> speeds;
                std::array<std::vector<int>, 4> responses;
                std::map<std::string, int> constants;
            };

            /**
             * The depth of the floor of the cell, in units (the digit of the map times a number): the ship can't go
             * deeper. The cells outside the map are not asked for.
             */
            typedef std::function<int(int column, int row)> Floor;

            /** Cells on each side of the map. */
            static constexpr int CELLS = 64;

            /**
             * Gives the ship what it needs.
             *
             * @return False if something is missing.
             */
            bool SetUp(const Settings& settings);

            /** Puts the ship still, in neutral, at a position in units. */
            void Start(const float x, const float depth, const float z);

            /** Starts at the place and with the angles of the record that the installer read. */
            void StartAtRecord();

            /** One frame (1/30 of a second). */
            void Step(const uint16_t held, const Floor& floor);

            /** Position in raw units (1/4096 of a unit): x, depth (down), z. */
            const std::array<int, 3>& GetPosition() const{return position_;}

            /** Angles in 1/4096 of a turn: pitch, yaw, roll. */
            const std::array<int, 3>& GetAngles() const{return angles_;}

            /** The gear, 0 to 18 (the ends are the extra speed). */
            int GetGear() const{return gear_;}

            /** The speed of the gear. */
            int GetSpeed() const{return speed_;}

            /** What the arrows tilt: pitch, yaw and roll that the camera adds to its angles (0x978a34 to 0x978a38). */
            std::array<int, 3> GetTilt() const;

            /**
             * If the arrows move the controls of the tilt: the view of the camera says (0x978a8c); the ship at the
             * gear 9 (stopped) does not tilt either (0x78ecc1).
             */
            void SetTilting(const bool on){tilting_ = on;}

            /**
             * The change that the ship made to its pitch the last frame when it lifted its nose from the floor or from
             * the surface, which the camera follows: the amount, and if the pitch went to 0 (the camera goes to 0 too).
             */
            int GetPitchNudge() const{return nudge_;}
            bool IsPitchSnapped() const{return snapped_;}

            /** Whether the last frame the ship hit the floor or the end of the map. */
            bool IsBlocked() const{return blocked_;}

            /** The cell (column, row) of a position in raw units. */
            static std::array<int, 2> Cell(const int x, const int z);

            /** A number that the installer read, 0 if there is none. */
            int Constant(const std::string& name) const;

        private:

            void Control(const uint16_t held, const Floor& floor);
            void Move(const Floor& floor);

            Settings settings_;
            bool ready_ = false;
            std::array<int, 3> position_{};
            std::array<int, 3> angles_{};
            /** What the arrows ask: pitch, yaw and roll, from -16 to 16. */
            std::array<int, 3> controls_{};
            int gear_ = 9;
            int speed_ = 0;
            bool blocked_ = false;
            bool tilting_ = true;
            int nudge_ = 0;
            bool snapped_ = false;
            int cell_floor_ = 0;
    };
}
