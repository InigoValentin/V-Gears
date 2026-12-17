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

#include <string>
#include <vector>
#include <Ogre.h>

namespace VGears{

    /**
     * The sky of the snowboard minigame, drawn on the screen behind the course as ff7.exe draws it, on a screen
     * of 320 by 240 pixels: bands of colour that go from the colour of their top to the one of their bottom, and in
     * the story a panorama of mountains, in pieces of textures side by side, that scrolls as the camera turns and
     * goes up and down as it looks up and down. The rest of the screen is cleared to a colour.
     */
    class SnowboardSky{

        public:

            struct Band{
                int top = 0;
                int height = 0;
                Ogre::ColourValue top_colour;
                Ogre::ColourValue bottom_colour;
            };

            /** The sky, as the installer reads it from ff7.exe. */
            struct Settings{
                /** The textures of the panorama, from its left; none for no panorama. */
                std::vector<std::string> panorama;
                int panorama_width = 0;
                int angle_shift = 0;
                int panorama_top = 0;
                int strip_width = 0;
                int strip_height = 0;
                int band_offset = 0;
                std::vector<Band> bands;
                Ogre::ColourValue clear = Ogre::ColourValue::White;
            };

            /** A rectangle on the screen, in pixels from its middle, with y down. */
            struct Quad{
                float left = 0;
                float top = 0;
                float right = 0;
                float bottom = 0;
                /** For a band. */
                Ogre::ColourValue top_colour;
                Ogre::ColourValue bottom_colour;
                /** For a piece of the panorama: its texture, and the part of it across, 0 to 1. -1 for a band. */
                int texture = -1;
                float u_left = 0;
                float u_right = 0;
            };

            /** Half of the width and of the height of the screen of the game, in pixels. */
            static const int HALF_WIDTH = 160;
            static const int HALF_HEIGHT = 120;

            /**
             * Places the bands and the pieces of the panorama, as ff7.exe does.
             *
             * @param settings The sky.
             * @param yaw Turn of the camera around the vertical, in 4096ths of a turn, as ff7.exe has it.
             * @param pitch Turn of the camera up and down, in 4096ths of a turn, positive down.
             * @return The bands, and then the pieces of the panorama.
             */
            static std::vector<Quad> Layout(const Settings& settings, const int yaw, const int pitch);

            /**
             * The angles ff7.exe would have for a camera looking in a direction.
             *
             * @param direction Where the camera looks, in the frame of the engine.
             * @param yaw The turn around the vertical, in 4096ths of a turn.
             * @param pitch The turn up or down, in 4096ths of a turn, positive down.
             */
            static void Angles(const Ogre::Vector3& direction, int& yaw, int& pitch);

            /**
             * Creates the sky in the scene, and clears the viewport to its colour.
             *
             * @param settings The sky.
             * @param resource_group Group of the materials of the textures.
             */
            void Create(const Settings& settings, const std::string& resource_group);

            /** Removes it, and gives the viewport its colour back. */
            void Destroy();

            /** Draws it for the direction of a camera. */
            void Update(const Ogre::Vector3& direction);

            /**
             * Covers the whole picture with a colour, over the course: the end of the story (0x723f13, 0x723f95).
             *
             * @param colour The colour, with its opacity. Nothing is drawn when it is not opaque at all.
             */
            void SetFade(const Ogre::ColourValue& colour);

        private:

            /** A material of the sky that is drawn behind everything. */
            std::string BackgroundMaterial(const std::string& material, const std::string& resource_group);

            Settings settings_;
            Ogre::ManualObject* bands_ = nullptr;
            Ogre::ManualObject* panorama_ = nullptr;
            Ogre::ManualObject* fade_ = nullptr;
            std::string fade_material_;
            Ogre::SceneNode* node_ = nullptr;
            std::string resource_group_;
            std::string colour_material_;
            std::vector<std::string> panorama_materials_;
            std::vector<std::string> created_materials_;
            Ogre::ColourValue viewport_colour_;
    };
}
