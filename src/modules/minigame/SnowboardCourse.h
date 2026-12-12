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
#include <vector>
#include <OgreColourValue.h>
#include <OgreQuaternion.h>
#include <OgreVector.h>

namespace VGears{

    /**
     * The slope of the snowboard minigame, as ff7.exe builds it.
     *
     * The slope is made of blocks: grids of 7 by 7 points, in the units of the PlayStation, with y down, coloured
     * at each point. Tracks lay blocks one after another, each one at its position and turned around the vertical;
     * a track can fork into two at its end. The first row of colours of a block is the last one of the block
     * before it, so that they join.
     *
     * Points given by this class are in the frame of the engine: x as in the game, y up and z towards the
     * camera, in units of the game.
     */
    class SnowboardCourse{

        public:

            static const int SIDE = 7;
            static const int POINTS = SIDE * SIDE;

            struct Block{
                std::array<int, 4> header{};
                /** The points, in the frame of the PlayStation. */
                std::vector<Ogre::Vector3> points;
                std::vector<Ogre::ColourValue> colours;
                /** Three points per triangle. */
                std::vector<int> triangles;
                /**
                 * The fourth number of each point, which ff7.exe uses to ride on the block: the edges the regions
                 * of the block are cut at, how far the triangles under the rider are looked for, and the angles
                 * of the edges. Empty if the data has none.
                 */
                std::vector<int> measures;
                /** What the ground of each triangle is like (bits), for the ride. */
                std::vector<int> ground;
            };

            struct Placement{
                int block = 0;
                /** Where its first point goes, in the frame of the PlayStation. */
                Ogre::Vector3 position = Ogre::Vector3::ZERO;
                /** In 4096ths of a turn. */
                int yaw = 0;
                std::array<int, 4> scenery{};
            };

            struct Track{
                int previous = -1;
                std::array<int, 2> next{};
                std::vector<Placement> placements;
                /** Per placement, what is special about it for the ride (bits; 0x80 is the goal). */
                std::vector<int> flags;
                /** Whether a rider can't go into the track. */
                bool closed = false;
                /** Per placement, how many blocks after it are drawn, less one (empty if not known). */
                std::vector<int> ahead;
            };

            void Clear();

            /**
             * Adds a block. The lists are the ones of the installer: three numbers per point, per colour (0 to 255)
             * and per triangle.
             *
             * @return False if they are not of a block, and then it is not added.
             */
            bool AddBlock(
              const std::array<int, 4>& header, const std::vector<int>& points, const std::vector<int>& colours,
              const std::vector<int>& triangles
            );

            /**
             * Adds a track. The lists have a number per block, but three per position and four per scenery.
             *
             * @return False if they don't match or name blocks that don't exist, and then it is not added.
             */
            bool AddTrack(
              const int previous, const int next_1, const int next_2, const std::vector<int>& blocks,
              const std::vector<int>& positions, const std::vector<int>& yaws, const std::vector<int>& scenery
            );

            /**
             * Adds what the ride needs to a block.
             *
             * @param block The block.
             * @param measures A number per point.
             * @param ground A number per triangle.
             * @return False if the block doesn't exist or the lists don't fit, and then nothing is changed.
             */
            bool SetBlockRide(const int block, const std::vector<int>& measures, const std::vector<int>& ground);

            /**
             * Adds what the ride needs to a track.
             *
             * @param track The track.
             * @param flags A number per placement.
             * @param closed Whether a rider can't go into the track.
             * @param ahead Per placement, how many blocks after it are drawn, less one; or none.
             * @return False if the track doesn't exist or a list doesn't fit, and then nothing is changed.
             */
            bool SetTrackRide(
              const int track, const std::vector<int>& flags, const bool closed, const std::vector<int>& ahead = {}
            );

            /** Whether every block and track has what the ride needs. */
            bool CanRide() const;

            /** Whether there are blocks and tracks, and the tracks lead only to tracks that exist. */
            bool IsComplete() const;

            const std::vector<Block>& GetBlocks() const{return blocks_;}
            const std::vector<Track>& GetTracks() const{return tracks_;}

            /** A point of a placed block, in the frame of the engine. */
            Ogre::Vector3 GetPoint(const int track, const int placement, const int point) const;

            /** The colour of a point of a placed block, joined to the block before it. */
            Ogre::ColourValue GetColour(const int track, const int placement, const int point) const;

            /** The turn of a placed block, and of its scenery, in the frame of the engine. */
            Ogre::Quaternion GetOrientation(const int track, const int placement) const;

            /** Where a placed block starts, in the frame of the engine. */
            Ogre::Vector3 GetPosition(const int track, const int placement) const;

            /** Turns a point of the PlayStation to the frame of the engine. */
            static Ogre::Vector3 ToEngine(const Ogre::Vector3& point);

        private:

            std::vector<Block> blocks_;
            std::vector<Track> tracks_;
    };
}
