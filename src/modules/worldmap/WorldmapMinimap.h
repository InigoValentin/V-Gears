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

#include <OgreVector3.h>

namespace Ogre{
    class ManualObject;
}

namespace VGears {

    /**
     * The map of the overworld that is shown over the screen, with a mark where the player is. A button
     * changes it between small (in a corner), big and hidden.
     */
    class WorldmapMinimap{

        public:

            /// Changes to the next size.
            void Toggle();

            /**
             * Draws the map and the mark.
             *
             * @param[in] u Position of the player across the map, from 0 (west) to 1 (east).
             * @param[in] v Position of the player down the map, from 0 (north) to 1 (south).
             * @param[in] heading Direction of the player, in radians around the vertical axis (0 is south).
             * @param[in] aspect Width of the screen divided by its height.
             */
            void Show(const float u, const float v, const float heading, const float aspect);

            /// Hides the map.
            void Hide();

        private:

            enum class Size{SMALL, BIG, HIDDEN};
            Size size_ = Size::SMALL;
            Ogre::ManualObject* map_ = nullptr;
            Ogre::ManualObject* mark_ = nullptr;
    };
} // namespace VGears
