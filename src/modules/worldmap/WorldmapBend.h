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

#include <OgrePass.h>

namespace VGears{

    /**
     * The bend of the terrain of the world map: ff7.exe draws the ground lower the further it is from the camera, so
     * the world looks round and the far land goes under the horizon (0x75525d, for each block of the map).
     *
     * For each vertex, with the units of the game (4096 a world unit, the heights grow up): d is a quarter of its
     * depth in front of the camera, minus a start (5000, 2500 with the Highwind, 0xdf5bc0). If d is positive, the
     * vertex goes down by (d / 64 + |x| / 32) squared, where x is its distance to the middle of the screen in pixels of
     * the 640 x 480 screen of the PC.
     *
     * It is done by the shaders of the materials of the terrain, which also draw their texture and the fog.
     */
    namespace WorldmapBend{

        /**
         * Gives the shaders of the bend to the pass of a material of the terrain.
         *
         * @param[in] pass The pass, with the texture in its first unit.
         * @param[in] scheme Material scheme of the viewport: the technique of the pass is moved to it, so a generator of
         * shaders doesn't replace it.
         */
        void Apply(Ogre::Pass* pass, const Ogre::String& scheme);

        /**
         * Sets the bend for the next frames.
         *
         * @param[in] start Depth (the quarter, in units of the game) where the ground starts to go down.
         * @param[in] pixels_per_unit Pixels of the screen of the PC (480 high) that a unit of x / depth is: the
         * projection distance of 240 high, twice.
         */
        void Set(const float start, const float pixels_per_unit);

        /**
         * How much a point goes down, in world units, as the shaders do it.
         *
         * @param[in] depth Distance in front of the camera, in world units.
         * @param[in] x Distance to the middle of the view, to the side, in world units at that depth.
         * @param[in] start As in {@see Set}.
         * @param[in] pixels_per_unit As in {@see Set}.
         * @return How much lower it is drawn, in world units.
         */
        float Drop(const float depth, const float x, const float start, const float pixels_per_unit);

    }
}
