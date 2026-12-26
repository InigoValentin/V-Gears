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
#include <string>
#include <vector>
#include <Ogre.h>

namespace VGears{

    /**
     * The submarine minigame (minigame 4).
     *
     * First scene: it shows what the installer read from ff7.exe (game/minigame/submarine/submarine.lua), the
     * map of a stage as columns, and the models of the ships at the points of the stage, seen from a camera that
     * the player moves. It has none of the rules of the game yet. The numbers of the maps and the axes of the
     * points are not understood yet, so what is shown is a guess.
     */
    class SubmarineModule : public Ogre::Singleton<SubmarineModule>, public Ogre::FrameListener{

        public:

            /** Units of the models in a cell of the map. */
            static constexpr float CELL = 64.0f;

            SubmarineModule() = default;
            ~SubmarineModule() override;

            /** Removes the models, the map and the ships. */
            void Clear();

            /**
             * Adds a model of a ship.
             *
             * @param points x, y, z of each point.
             * @param triangles Three indices of points for each triangle.
             * @param colours Red, green and blue (0 to 255) of each corner of each triangle.
             */
            void AddModel(const std::vector<int>& points, const std::vector<int>& triangles, const std::vector<int>& colours);

            /** Sets the map: rows of digits. */
            void SetMap(const std::vector<std::string>& rows){map_ = rows;}

            /**
             * Adds a ship.
             *
             * @param model The model, from 0.
             * @param position The position in cells (x, y, z of the points of a stage).
             */
            void AddShip(const int model, const std::array<int, 3>& position){ships_.push_back({model, position});}

            /**
             * Shows the scene.
             *
             * @return False if there is no model or the scene can't be created.
             */
            bool Start();

            /** Removes the scene and gives the camera back. */
            void Stop();

            /** Whether the player has left (CANCEL). */
            bool IsFinished() const{return finished_;}

            bool frameStarted(const Ogre::FrameEvent& event) override;

        private:

            struct Model{
                std::vector<Ogre::Vector3> points;
                std::vector<int> triangles;
                std::vector<Ogre::ColourValue> colours;
            };

            struct Ship{
                int model;
                std::array<int, 3> position;
            };

            void CreateMap();
            void CreateShip(const Ship& ship, const size_t number);
            void DestroyScene();
            void UpdateCamera();

            std::vector<Model> models_;
            std::vector<std::string> map_;
            std::vector<Ship> ships_;
            bool running_ = false;
            bool finished_ = false;
            Ogre::SceneNode* root_ = nullptr;
            std::vector<Ogre::MovableObject*> objects_;
            Ogre::Vector3 position_;
            float yaw_ = 0;
            float pitch_ = 0;
            Ogre::Vector3 camera_position_;
            Ogre::Quaternion camera_orientation_;
            Ogre::Radian camera_fov_;
            float far_clip_ = 0;
            float near_clip_ = 0;
    };
}
