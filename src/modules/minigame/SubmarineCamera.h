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
#include <map>
#include <string>

namespace VGears{

    /**
     * The camera of the submarine minigame, as ff7.exe moves it (0x78e310, the control at 0x78e730 and the changes of
     * view at 0x78ef0a and 0x78f1f3).
     *
     * The angles are in 1/4096 of a turn and have the same meaning as the angles of the ship (pitch, yaw, roll): the
     * camera is put at a distance behind the ship, looking along them. There are five views (the numbers that the
     * installer read): R2 goes through the first four and R1 goes to the fifth, the map, and back. A change takes 16
     * frames, the start of a stage takes 128 and the end of the mission 256.
     */
    class SubmarineCamera{

        public:

            /** The bits of the buttons, as in SubmarineShip. */
            enum Button : uint16_t{R2 = 0x2, R1 = 0x8, UP = 0x1000, RIGHT = 0x2000, DOWN = 0x4000, LEFT = 0x8000};

            /** Gives the camera the numbers that the installer read (the constants of the ship).
             *
             * @return False if some are missing.
             */
            bool SetUp(const std::map<std::string, int>& constants);

            /**
             * Puts the camera in a view, with the swoop of the start of a stage.
             *
             * @param view The number of the view, from 0.
             * @param pitch Pitch of the ship.
             * @param yaw Yaw of the ship.
             */
            void Start(const int view, const int pitch, const int yaw);

            /**
             * One frame.
             *
             * @param pressed The buttons that went down this frame.
             * @param held The buttons that are down.
             * @param pitch Pitch of the ship.
             * @param yaw Yaw of the ship.
             * @param tilt What the arrows add to the angles of the camera: pitch, yaw and roll.
             */
            void Step(const uint16_t pressed, const uint16_t held, const int pitch, const int yaw, const std::array<int, 3>& tilt);

            /** The end of the mission: the camera turns away in a swoop (0x775618). */
            void End();

            /** A ship that lifts its nose from the floor takes the camera with it (0x78f4c4). */
            void Nudge(const int delta, const bool snap, const int pitch);

            /** The angles of the camera: pitch, yaw, roll. */
            const std::array<int, 3>& GetAngles() const{return angles_;}

            /** Distance to the ship, in units. */
            int GetDistance() const{return distance_;}

            /** The projection distance (0x978738): the field of view is 2 atan(120 / this). */
            int GetLens() const{return lens_;}

            /** The view, 0 to 3. */
            int GetView() const{return view_;}

            /** If the map (the fifth view) is on. */
            bool IsMap() const{return map_;}

            /** If the arrows tilt the ship (a flag of the view, 0x978a8c). */
            bool Tilts() const{return tilts_;}

            /** If a change of view is going on. */
            bool IsMoving() const{return moving_;}

            /** What the camera lags behind the ship: pitch and yaw (0x978a44 and 0x978a46). */
            int GetLagPitch() const{return lag_pitch_;}
            int GetLagYaw() const{return lag_yaw_;}

        private:

            static const int VIEWS = 5;
            static const int TURN = 0x1000;

            int Constant(const std::string& name) const;
            int View(const int view, const char* field) const;
            void ChangeView(const int view);
            void Swoop(const std::array<int, 3>& from, const std::array<int, 3>& target, const std::array<int, 3>& delta,
              const int from_distance, const int to_distance, const int from_lens, const int to_lens, const int step);
            void Lag(const uint16_t held, const int pitch, const int yaw);
            void Move();
            void Update(const std::array<int, 3>& tilt);

            std::map<std::string, int> constants_;
            bool ready_ = false;
            int view_ = 0;
            bool map_ = false;
            /** The offsets of the view (0x978a3c, 0x978a3e, 0x978a40). */
            std::array<int, 3> offsets_{};
            int distance_ = 0;
            int lens_ = 0;
            bool tilts_ = true;
            bool lags_ = false;
            int lag_pitch_ = 0;
            int lag_yaw_ = 0;
            std::array<int, 3> angles_{};
            /** The change that is going on: where it starts, where it ends, how far it is and how fast it goes. */
            bool moving_ = false;
            std::array<int, 3> from_{};
            std::array<int, 3> target_{};
            std::array<int, 3> delta_{};
            int from_distance_ = 0;
            int to_distance_ = 0;
            int from_lens_ = 0;
            int to_lens_ = 0;
            int progress_ = 0;
            int step_ = 0;
    };
}
