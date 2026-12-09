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
#include <map>
#include <string>
#include <vector>
#include <Ogre.h>
#include "modules/minigame/HighwayRoad.h"

namespace VGears{

    /**
     * The road of the motorbike chase on the screen, with its scenery and background.
     *
     * The riders stay near the origin of the scene and the world goes by: the road is placed so that where they
     * ride is level, with its direction towards the back of the scene.
     */
    class HighwayScenery{

        public:

            /** Layers of the background: skyline, clouds, pillars and sky. */
            static const int LAYERS = 4;

            /** Units of the scene per unit of the game. */
            static const float SCALE;

            /** A piece next to the road, see installer/formats/HighwayData.h. */
            struct Piece{
                int unit = 0;
                int stream = 0;
                int piece = 0;
                int x = 0;
                int height = 0;
                int flags = 0;
                int yaw = 0;
            };

            /** Where the numbers of ff7.exe that it needs are given. */
            struct Settings{
                /** Length of a unit of road. */
                int segment_length = 0;
                /** How far inside of the width of the road its asphalt ends. */
                int road_edge = 0;
                /** Height of the barriers, y down. */
                int barrier_height = 0;
                /** How far ahead of the distance gone by the riders are. */
                int rider_ahead = 0;
                /** Units of road that are seen. */
                int road_drawn = 0;
                /** Texture of the asphalt after which the road ends. */
                int road_end_tile = 0;
            };

            /** Forgets the data. */
            void Clear();

            HighwayRoad& GetRoad(){return road_;}
            void SetPieceName(const int number, const std::string& name){piece_names_[number] = name;}
            void AddAsphalt(const std::string& name){asphalt_.push_back(name);}
            void AddBarrier(const std::string& name){barriers_.push_back(name);}
            void AddPiece(const Piece& piece){pieces_.push_back(piece);}
            void AddSwitch(const int time, const int layer, const bool on){switches_.push_back({time, layer, on});}
            void SetBackground(const int layer, const int piece);
            void SetScales(const float piece, const float background, const float drop);

            /** Whether there is a road to draw. */
            bool IsComplete() const{return has_road_ && !asphalt_.empty() && !barriers_.empty();}

            /** Marks that a road has been given. */
            void SetHasRoad(){has_road_ = true;}

            /**
             * Builds the road and its scenery.
             *
             * @param[in] root Node to put everything in.
             * @param[in] group Resource group of the meshes and textures.
             * @param[in] settings Numbers of ff7.exe.
             * @param[in] units Units of road gone by when the chase ends.
             * @param[in] middle Distance ahead of the riders that is at the origin of the scene.
             */
            void Create(
              Ogre::SceneNode* root, const std::string& group, const Settings& settings, const int units,
              const float middle
            );

            /** Removes what Create made. */
            void Destroy();

            /**
             * Moves the world.
             *
             * @param[in] travelled Distance gone by, in game units.
             */
            void Update(const float travelled);

            /**
             * Where a place of the chase is in the scene.
             *
             * @param[in] x Position across the road.
             * @param[in] z Position along the road, from the riders.
             * @param[in] height Height over the road.
             */
            Ogre::Vector3 ToScene(const float x, const float z, const float height = 0) const;

            /** Straight up in the scene, whatever the road does. */
            Ogre::Vector3 Up() const;

            /** How the road is turned in the scene at a position along it. */
            Ogre::Quaternion Orientation(const float z) const;

        private:

            struct Switch{
                int time;
                int layer;
                bool on;
            };

            /** A piece with its place in the scene. */
            struct Placed{
                int unit = 0;
                std::string mesh;
                Ogre::Vector3 position;
                Ogre::Quaternion orientation;
                Ogre::SceneNode* node = nullptr;
                Ogre::Entity* entity = nullptr;
            };

            void CreateRoad(const std::string& group);
            void PlacePieces();
            void CreateBackground();
            void Show(Placed& placed, const bool visible);
            /** The material of a texture of the road, made if it doesn't exist. */
            std::string RoadMaterial(const std::string& texture, const std::string& group) const;

            HighwayRoad road_;
            Settings settings_;
            std::map<int, std::string> piece_names_;
            std::vector<std::string> asphalt_;
            std::vector<std::string> barriers_;
            std::vector<Piece> pieces_;
            std::vector<Switch> switches_;
            std::array<int, LAYERS> background_pieces_{};
            float piece_scale_ = 1;
            float background_scale_ = 1;
            float background_drop_ = 0;
            bool has_road_ = false;

            std::string group_;
            float middle_ = 0;
            /** The last unit of road that is drawn. */
            int last_unit_ = 0;
            Ogre::SceneNode* node_ = nullptr;
            std::vector<Ogre::ManualObject*> chunks_;
            std::vector<Placed> placed_;
            /** For each unit of road, the first of the placed pieces that is at it or after. */
            std::vector<size_t> first_of_unit_;
            /** The range of the placed pieces that is shown. */
            size_t shown_first_ = 0;
            size_t shown_end_ = 0;
            std::array<Placed, LAYERS> background_;
            /** Where the riders are along the road, and the view of the world from there. */
            float riders_ = 0;
            Ogre::Vector3 view_position_ = Ogre::Vector3::ZERO;
            Ogre::Matrix3 view_inverse_ = Ogre::Matrix3::IDENTITY;
    };
}
