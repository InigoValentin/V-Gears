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

#include <OgreColourValue.h>
#include <OgreVector3.h>

namespace Ogre{
    class Camera;
    class ManualObject;
}

namespace VGears {

    /**
     * The sky of the overworld, drawn on the screen as ff7.exe does (0x74a2c0, 0x74a958): a gradient from the
     * colour of the top to the one of the horizon, a strip of clouds over the horizon, and the Meteor when the
     * story has it. The horizon is not the one of a flat world: it is a point not far ahead, below the far land,
     * which bends down out of sight.
     */
    class WorldmapSky{

        public:

            /**
             * Creates the sky, if it wasn't, and shows it.
             *
             * @param[in] meteor True to show the Meteor.
             */
            void Show(const bool meteor);

            /**
             * Colours the sky as a light of the map does.
             *
             * @param[in] amount How much of the light there is, 0 to 1.
             * @param[in] top Colour of the top of the sky with the light.
             * @param[in] horizon Colour of the horizon with the light.
             */
            void SetLight(const float amount, const Ogre::ColourValue& top, const Ogre::ColourValue& horizon);

            /// Gets the colour of the horizon, with the light of the map that there is.
            Ogre::ColourValue GetHorizonColour() const;

            /// Hides the sky.
            void Hide();

            /**
             * Places the sky on the screen for the camera.
             *
             * @param[in] camera The camera of the world map, already placed for the frame.
             * @param[in] target The point that the camera looks at (the entity, at its height).
             * @param[in] bend_start Distance at which the ground starts to bend down, in units of the game (5000,
             * 2500 with the Highwind). The clouds are lower when it is further.
             */
            void Update(const Ogre::Camera* camera, const Ogre::Vector3& target, const float bend_start);

            /**
             * Gets the row of the horizon of the sky, in rows of a screen 240 high, as ff7.exe does (0x74a2c0): 26
             * rows under a point 16384 units of the game ahead of the target, at its height.
             *
             * @param[in] camera The camera of the world map.
             * @param[in] target The point that the camera looks at.
             * @return The row of the horizon. It can be out of the screen.
             */
            static float GetHorizonRow(const Ogre::Camera* camera, const Ogre::Vector3& target);

        private:

            /// Fills the gradient of the sky, with its colours, for a row of the horizon.
            void BuildGradient();

            float light_ = 0.0f;
            Ogre::ColourValue light_top_;
            Ogre::ColourValue light_horizon_;
            /// Row of the horizon of the last frame, in rows of a screen 240 high.
            float horizon_row_ = 120.0f;
            /// Width of the screen, in rows (the screen is 240 rows high).
            float screen_width_ = 320.0f;
            /// Scroll of the clouds, 0 to 256 pixels (0xe1a508).
            float cloud_scroll_ = 0.0f;
            /// Direction of the camera that the clouds were scrolled for, in units of the game (4096 a turn).
            float cloud_yaw_ = 0.0f;
            /// Whether cloud_yaw_ has been set.
            bool cloud_yaw_set_ = false;
            Ogre::ManualObject* dome_ = nullptr;
            Ogre::ManualObject* clouds_ = nullptr;
            Ogre::ManualObject* meteor_ = nullptr;
    };
} // namespace VGears
