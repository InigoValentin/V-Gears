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
    class ManualObject;
}

namespace VGears {

    /**
     * The sky of the overworld: a dome around the camera with the clouds of the game at the horizon, and
     * the Meteor when the story has it.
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

            /// Keeps the sky around the camera.
            void Update(const Ogre::Vector3& camera_position);

        private:

            /// Fills the dome with its colours.
            void BuildDome();

            float light_ = 0.0f;
            Ogre::ColourValue light_top_;
            Ogre::ColourValue light_horizon_;
            Ogre::ManualObject* dome_ = nullptr;
            Ogre::ManualObject* clouds_ = nullptr;
            Ogre::ManualObject* meteor_ = nullptr;
    };
} // namespace VGears
