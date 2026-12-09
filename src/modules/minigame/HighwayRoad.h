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
#include <OgreMatrix3.h>
#include <OgreVector3.h>

namespace VGears{

    /**
     * The shape of the road of the motorbike chase, as ff7.exe builds it (0x657183).
     *
     * The road is made of units of road of the same length. The data of the game says which stretches it has,
     * and each unit turns, banks and slopes as its stretch says.
     *
     * Positions are in the units and axes of ff7.exe: x to the right, y down, z forward. Angles are in 4096ths
     * of a turn.
     */
    class HighwayRoad{

        public:

            /** Turn of a stretch. */
            enum Turn{STRAIGHT = 0, RIGHT = 1, LEFT = 2};

            /** A stretch of road. */
            struct Stretch{
                int turn = STRAIGHT;
                /** Radius of the curve, in units of road. */
                int radius = 0;
                /** Units of road. */
                int length = 0;
                /** Angle the road is banked at the end of the stretch. */
                int bank = 0;
                /** Angle it slopes at the end of the stretch, positive uphill. */
                int pitch = 0;
                int width = 0;
                /** Which surface it has, see AddSurface. */
                int surface = 0;
            };

            /** A unit of road. */
            struct Segment{
                /** Its far end. */
                Ogre::Vector3 position = Ogre::Vector3::ZERO;
                int pitch = 0;
                int heading = 0;
                int bank = 0;
                int width = 0;
                /** Texture of its asphalt. */
                int surface = 0;
            };

            /** Forgets the road. */
            void Clear();

            void AddStretch(const Stretch& stretch){stretches_.push_back(stretch);}

            /** Adds a surface: the textures of the asphalt that repeat along a stretch, one per unit. */
            void AddSurface(const std::vector<int>& textures){surfaces_.push_back(textures);}

            /**
             * Builds the units of road.
             *
             * @param[in] segment_length Length of a unit of road.
             * @param[in] units Units to build. There are fewer if the stretches end before.
             */
            void Build(const int segment_length, const int units);

            const std::vector<Segment>& GetSegments() const{return segments_;}

            /**
             * A place on the road.
             *
             * @param[in] distance Distance along the road, in game units.
             * @param[in] offset Offset from the middle of the road there: x across it, y down from it.
             * @return The position, or zero if there is no road.
             */
            Ogre::Vector3 Place(const float distance, const Ogre::Vector3& offset) const;

            /** How the road is turned at a distance along it. */
            Ogre::Matrix3 Rotation(const float distance) const;

            /** Which way the road goes at a distance along it: its heading and slope, without its bank. */
            Ogre::Matrix3 Direction(const float distance) const;

            /** The rotation of a unit of road turned by an angle more, without its bank and slope if upright. */
            static Ogre::Matrix3 Rotation(const Segment& segment, const int yaw, const bool upright);

            /** The rotation of a unit of road, which is what its sides are placed with. */
            static Ogre::Matrix3 Rotation(const int pitch, const int heading, const int bank);

            /** The angle a curve turns in each unit of road. */
            static int TurnStep(const int radius);

        private:

            /** The two units around a distance, and how far it is from the first to the second. */
            float Find(const float distance, size_t& first, size_t& second) const;

            int segment_length_ = 0;
            std::vector<Stretch> stretches_;
            std::vector<std::vector<int>> surfaces_;
            std::vector<Segment> segments_;
    };
}
