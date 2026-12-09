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

#include <vector>
#include "modules/minigame/HighwayGame.h"

namespace VGears{

    /**
     * Where the camera of the motorbike chase looks from, as ff7.exe has it (0x65a3ec).
     *
     * It follows Cloud, plays recorded paths around where it would be, or watches him go by from a side of the
     * road. All positions are places of the road in game units.
     */
    class HighwayCamera{

        public:

            enum Mode{CHASE, PATH, ROADSIDE};

            /** The changes of the timeline, numbered as the installer writes them. */
            enum Event{BACK_TO_CHASE = 0, INTRO = 1, ROADSIDE_FAR = 2, ROADSIDE_NEAR = 3};

            /** A place seen from the road. */
            struct Spot{
                /** Position across the road. */
                float x = 0;
                /** Position along the road, from the riders. */
                float z = 0;
                /** Height over the road, straight up. */
                float height = 0;
            };

            struct View{
                Spot eye;
                Spot target;
                /** How much the camera rises to see over something close to it. */
                float lift = 0;
            };

            /**
             * Goes back to following Cloud.
             *
             * @param[in] rules The numbers of ff7.exe.
             * @param[in] paths The recorded paths, three numbers per frame.
             */
            void Start(const HighwayGame::Rules& rules, const std::vector<std::vector<int>>& paths);

            /** Follows Cloud. */
            void Chase(){mode_ = CHASE;}

            /** Plays a recorded path, at a number of 65536ths of its frames per frame. */
            void PlayPath(const int path, const int speed);

            /** Watches from a side of the road. @param[in] travelled Game units of road gone by. */
            void Roadside(const float travelled, const int ahead);

            /** Does a change of the timeline. */
            void Do(const Event event, const float travelled);

            /** Moves the paths forward a frame of the game. */
            void Advance();

            Mode GetMode() const{return mode_;}

            /**
             * What the camera sees.
             *
             * @param[in] travelled Game units of road gone by.
             * @param[in] cloud Where Cloud is.
             * @param[in] nearest Distance from the camera to what is closest to it, other than Cloud.
             */
            View GetView(const float travelled, const HighwayGame::Body& cloud, const float nearest) const;

        private:

            HighwayGame::Rules rules_;
            std::vector<std::vector<int>> paths_;
            Mode mode_ = CHASE;
            int path_ = 0;
            /** Where it is in the path, and how much it advances each frame, in 65536ths of its frames. */
            long long time_ = 0;
            int speed_ = 0;
            /** Where along the road the roadside view is. */
            float roadside_ = 0;
    };
}
