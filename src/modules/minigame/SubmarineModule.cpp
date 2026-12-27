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

#include <algorithm>
#include <cmath>
#include <random>
#include <OgreManualObject.h>
#include <OgreMaterialManager.h>
#include <OgreRoot.h>
#include <OgreSceneManager.h>
#include "common/Logger.h"
#include "engine/entity/EntityManager.h"
#include "engine/graphics/CameraManager.h"
#include "engine/input/InputManager.h"
#include "engine/Timer.h"
#include "modules/minigame/SubmarineModule.h"

template<> VGears::SubmarineModule* Ogre::Singleton<VGears::SubmarineModule>::msSingleton = nullptr;

namespace VGears{

    namespace{

        const char* const RESOURCE_GROUP = "MINIGAME_MODELS";
        const char* const COLOUR_MATERIAL = "submarine/colour";
        /** Rows of the map in each piece. */
        const size_t PIECE_ROWS = 8;
        /** Units that a digit of the map is deep (the digit shifted by 6, 0x7957c1) and the bottom of the drawing. */
        const float DIGIT_DEPTH = 64.0f;
        const float MAP_BOTTOM = -1200.0f;
        /** Units of a ship for each unit of depth of the points of a stage (a guess). */
        const float DEPTH_UNIT = 64.0f;
        const float NEAR_CLIP = 8.0f;
        const float FAR_CLIP = 30000.0f;
        const float CAMERA_SPEED = 600.0f;
        const float CAMERA_TURN = 1.5f;
        /** The vertical field of view in degrees. */
        const float CAMERA_FOV = 60.0f;

        /** The material of the polygons that take the colours of their vertices; it is created the first time. */
        void CreateMaterial(){
            Ogre::MaterialManager& manager = Ogre::MaterialManager::getSingleton();
            if (manager.resourceExists(COLOUR_MATERIAL, RESOURCE_GROUP)) return;
            Ogre::MaterialPtr material = manager.create(COLOUR_MATERIAL, RESOURCE_GROUP);
            Ogre::Pass* pass = material->getTechnique(0)->getPass(0);
            pass->setLightingEnabled(false);
            pass->setCullingMode(Ogre::CULL_NONE);
            // With the shaders that replace the fixed pipeline (Android) the colours of the vertices are ignored
            // unless the material says that they are tracked.
            pass->setVertexColourTracking(Ogre::TVC_AMBIENT | Ogre::TVC_DIFFUSE);
        }

        /** The colour of the floor of a cell: land is brown, and the sea gets darker with the depth. */
        Ogre::ColourValue DigitColour(const char digit){
            if (digit <= '0') return Ogre::ColourValue(0.55f, 0.45f, 0.3f);
            const float level = static_cast<float>(std::min(digit - '0', 8)) / 8.0f;
            return Ogre::ColourValue(0.55f - 0.45f * level, 0.8f - 0.5f * level, 0.9f - 0.4f * level);
        }
    }

    SubmarineModule::~SubmarineModule(){
        // The scene may be gone already, so nothing of it is touched.
        if (running_) Ogre::Root::getSingleton().removeFrameListener(this);
    }

    void SubmarineModule::Clear(){
        models_.clear();
        map_.clear();
        ships_.clear();
    }

    void SubmarineModule::AddModel(
      const std::vector<int>& points, const std::vector<int>& triangles, const std::vector<int>& colours
    ){
        Model model;
        // ff7.exe has y down: x stays, y and z turn around.
        for (size_t i = 0; i + 2 < points.size(); i += 3)
            model.points.emplace_back(static_cast<float>(points[i]), -static_cast<float>(points[i + 1]), -static_cast<float>(points[i + 2]));
        model.triangles = triangles;
        for (size_t i = 0; i + 2 < colours.size(); i += 3)
            model.colours.emplace_back(colours[i] / 255.0f, colours[i + 1] / 255.0f, colours[i + 2] / 255.0f);
        models_.push_back(model);
    }

    bool SubmarineModule::Start(){
        Stop();
        if (models_.empty()) return false;
        CreateMaterial();
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        root_ = scene->getRootSceneNode()->createChildSceneNode("Submarine");
        running_ = true;
        try{
            CreateMap();
            for (size_t i = 0; i < ships_.size(); ++ i) CreateShip(ships_[i], i);
            for (size_t i = 0; i < enemies_.Get().size(); ++ i)
                enemy_nodes_.push_back(CreateShip(Ship{enemies_.Get()[i].model, {0, 0, 0}}, ships_.size() + 1 + i));
            if (ship_ready_){
                // The player's ship starts where the exe says, and is drawn with the model of its record.
                ship_.StartAtRecord();
                ship_node_ = CreateShip(Ship{ship_.Constant("model"), {0, 0, 0}}, ships_.size());
                driving_ = ship_node_ != nullptr;
                torpedoes_.Clear();
                fire_held_ = false;
                // The shape of the torpedoes is not known yet: small copies of the model of the ship.
                for (size_t i = 0; i < SubmarineTorpedoes::COUNT; ++ i){
                    Ogre::SceneNode* node = CreateShip(Ship{ship_.Constant("model"), {0, 0, 0}}, ships_.size() + 1 + enemy_nodes_.size() + i);
                    if (node != nullptr){
                        node->setScale(0.15f, 0.15f, 0.15f);
                        node->setVisible(false);
                    }
                    torpedo_nodes_.push_back(node);
                }
                // The shots of the enemies: the same placeholder, smaller, and the mines.
                shots_.SetUp({0, 0, 0, ship_.Constant("shot_speed"), ship_.Constant("hit_damage")});
                shots_.Clear();
                torpedoes_.SetUp({ship_.Constant("launcher_side"), ship_.Constant("launcher_up"), ship_.Constant("launcher_recharge"), ship_.Constant("torpedo_speed"), ship_.Constant("hit_damage")});
                health_ = ship_.Constant("health");
                for (size_t i = 0; i < SubmarineTorpedoes::COUNT; ++ i){
                    Ogre::SceneNode* node = CreateShip(Ship{ship_.Constant("model"), {0, 0, 0}}, ships_.size() + 1 + enemy_nodes_.size() + SubmarineTorpedoes::COUNT + i);
                    if (node != nullptr){
                        node->setScale(0.1f, 0.1f, 0.1f);
                        node->setVisible(false);
                    }
                    shot_nodes_.push_back(node);
                }
                PlaceMines();
            }
        }
        catch (const Ogre::Exception& exception){
            LOG_ERROR("Could not create the submarine scene: " + exception.getDescription());
            DestroyScene();
            running_ = false;
            return false;
        }
        finished_ = false;
        ticks_ = 0;
        time_ = 0;
        // The camera starts above the middle of the map, looking along it.
        position_ = Ogre::Vector3(0, 3000, 3600);
        yaw_ = 0;
        pitch_ = -0.7f;
        Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        camera_position_ = camera->getPosition();
        camera_orientation_ = camera->getOrientation();
        camera_fov_ = camera->getFOVy();
        // The scroll of the field background moves the projection of the camera while the field is there: the
        // scene has to be drawn without it, with the camera it sets in each frame.
        CameraManager::getSingleton().SetMovieCamera(camera_position_, camera_orientation_, camera_fov_);
        camera->resetFrustumExtents();
        camera->setFOVy(Ogre::Radian(Ogre::Degree(CAMERA_FOV)));
        far_clip_ = camera->getFarClipDistance();
        camera->setFarClipDistance(FAR_CLIP);
        near_clip_ = camera->getNearClipDistance();
        camera->setNearClipDistance(NEAR_CLIP);
        Ogre::Root::getSingleton().addFrameListener(this);
        UpdateCamera();
        return true;
    }

    void SubmarineModule::Stop(){
        if (!running_) return;
        running_ = false;
        Ogre::Root::getSingleton().removeFrameListener(this);
        Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        camera->setPosition(camera_position_);
        camera->setOrientation(camera_orientation_);
        camera->setFOVy(camera_fov_);
        camera->setFarClipDistance(far_clip_);
        camera->setNearClipDistance(near_clip_);
        // The camera of the field, with its scroll.
        CameraManager::getSingleton().EndMovieCamera();
        DestroyScene();
    }

    void SubmarineModule::DestroyScene(){
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        for (Ogre::MovableObject* object : objects_) scene->destroyMovableObject(object);
        objects_.clear();
        if (root_ != nullptr){
            root_->removeAndDestroyAllChildren();
            scene->destroySceneNode(root_);
            root_ = nullptr;
        }
        ship_node_ = nullptr;
        enemy_nodes_.clear();
        torpedo_nodes_.clear();
        shot_nodes_.clear();
        mine_nodes_.clear();
        driving_ = false;
    }

    void SubmarineModule::CreateMap(){
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        const size_t rows = map_.size();
        for (size_t first = 0; first < rows; first += PIECE_ROWS){
            Ogre::ManualObject* piece = scene->createManualObject("SubmarineMap" + std::to_string(first));
            objects_.push_back(piece);
            piece->begin(COLOUR_MATERIAL, Ogre::RenderOperation::OT_TRIANGLE_LIST, RESOURCE_GROUP);
            uint32_t base = 0;
            for (size_t row = first; row < std::min(first + PIECE_ROWS, rows); ++ row){
                for (size_t column = 0; column < map_[row].size(); ++ column){
                    const char digit = map_[row][column];
                    if (digit < '0' || digit > '8') continue;
                    // The map is centred; the first row is the north (z up in the maps, 0x78fef2).
                    const float x0 = (static_cast<float>(column) - map_[row].size() / 2.0f) * SubmarineModule::CELL;
                    const float z0 = (static_cast<float>(row) - rows / 2.0f) * SubmarineModule::CELL;
                    // The top of the column is the floor of the sea: the depth is down.
                    const float height = -static_cast<float>(Floor(static_cast<int>(column), static_cast<int>(row))) * DIGIT_DEPTH;
                    const Ogre::ColourValue colour = DigitColour(digit);
                    for (int corner = 0; corner < 8; ++ corner){
                        piece->position(
                          x0 + ((corner & 1) != 0 ? SubmarineModule::CELL : 0.0f), (corner & 2) != 0 ? height : MAP_BOTTOM,
                          z0 + ((corner & 4) != 0 ? SubmarineModule::CELL : 0.0f)
                        );
                        piece->colour(colour * ((corner & 2) != 0 ? 1.0f : 0.5f));
                    }
                    static const int FACES[12][3] = {
                        {0, 1, 3}, {0, 3, 2}, {4, 6, 7}, {4, 7, 5}, {0, 2, 6}, {0, 6, 4},
                        {1, 5, 7}, {1, 7, 3}, {2, 3, 7}, {2, 7, 6}, {0, 4, 5}, {0, 5, 1}
                    };
                    for (const auto& face : FACES) piece->triangle(base + face[0], base + face[1], base + face[2]);
                    base += 8;
                }
            }
            if (base == 0){
                piece->end();
                continue;
            }
            piece->end();
            root_->createChildSceneNode()->attachObject(piece);
        }
    }

    Ogre::SceneNode* SubmarineModule::CreateShip(const Ship& ship, const size_t number){
        if (ship.model < 0 || ship.model >= static_cast<int>(models_.size())) return nullptr;
        const Model& model = models_[ship.model];
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        Ogre::ManualObject* object = scene->createManualObject("SubmarineShip" + std::to_string(number));
        objects_.push_back(object);
        object->begin(COLOUR_MATERIAL, Ogre::RenderOperation::OT_TRIANGLE_LIST, RESOURCE_GROUP);
        uint32_t index = 0;
        for (size_t t = 0; t + 2 < model.triangles.size(); t += 3){
            for (size_t corner = 0; corner < 3; ++ corner){
                const size_t point = static_cast<size_t>(model.triangles[t + corner]);
                if (point >= model.points.size()) continue;
                object->position(model.points[point]);
                const size_t colour = t + corner;
                object->colour(colour < model.colours.size() ? model.colours[colour] : Ogre::ColourValue::White);
                object->index(index ++);
            }
        }
        object->end();
        Ogre::SceneNode* node = root_->createChildSceneNode();
        node->attachObject(object);
        // A model has points of about 40 units; the points of a stage are cells of 64 units, in the three directions.
        node->setPosition(
          static_cast<float>(ship.position[0]) * SubmarineModule::CELL, -static_cast<float>(ship.position[1]) * DEPTH_UNIT,
          -static_cast<float>(ship.position[2]) * SubmarineModule::CELL
        );
        return node;
    }

    void SubmarineModule::UpdateCamera(){
        Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        camera->setPosition(position_);
        camera->setOrientation(
          Ogre::Quaternion(Ogre::Radian(yaw_), Ogre::Vector3::UNIT_Y) * Ogre::Quaternion(Ogre::Radian(pitch_), Ogre::Vector3::UNIT_X)
        );
    }

    int SubmarineModule::Floor(int column, int row) const{
        if (row < 0 || row >= static_cast<int>(map_.size()) || column < 0 || column >= static_cast<int>(map_[row].size())) return 0;
        // 0x795770: the depth of the floor of a cell is its digit plus a number of the exe, in cells of 64 units.
        return std::max(0, std::min(16, map_[row][column] - '0' + ship_.Constant("floor_offset")));
    }

    uint16_t SubmarineModule::ReadButtons(){
        const InputManager& input = InputManager::getSingleton();
        const std::pair<const char*, uint16_t> buttons[] = {
            {"L2", SubmarineShip::L2}, {"R2", SubmarineShip::R2}, {"L1", SubmarineShip::L1}, {"R1", SubmarineShip::R1},
            {"MENU", SubmarineShip::TRIANGLE}, {"CONFIRM", SubmarineShip::CIRCLE}, {"CANCEL", SubmarineShip::CROSS},
            {"EXTRA", SubmarineShip::SQUARE}, {"walk_up", SubmarineShip::UP}, {"walk_right", SubmarineShip::RIGHT},
            {"walk_down", SubmarineShip::DOWN}, {"walk_left", SubmarineShip::LEFT}
        };
        uint16_t held = 0;
        for (const auto& button : buttons) if (input.IsGameEventPressed(button.first)) held |= button.second;
        return held;
    }

    void SubmarineModule::UpdateShip(){
        // ff7.exe has y down and z the other way: x stays, y and z turn around.
        const std::array<int, 3>& position = ship_.GetPosition();
        const std::array<int, 3>& angles = ship_.GetAngles();
        const float turn = static_cast<float>(Ogre::Math::TWO_PI) / 4096.0f;
        const Ogre::Vector3 eye(position[0] / 4096.0f, -position[1] / 4096.0f, -position[2] / 4096.0f);
        const Ogre::Quaternion orientation =
          Ogre::Quaternion(Ogre::Radian(-angles[1] * turn), Ogre::Vector3::UNIT_Y)
          * Ogre::Quaternion(Ogre::Radian(angles[0] * turn), Ogre::Vector3::UNIT_X)
          * Ogre::Quaternion(Ogre::Radian(angles[2] * turn), Ogre::Vector3::UNIT_Z);
        if (ship_node_ != nullptr){
            ship_node_->setPosition(eye);
            ship_node_->setOrientation(orientation);
        }
        // A camera behind and over the ship (the camera of the game is not known yet).
        const Ogre::Vector3 ahead = orientation * -Ogre::Vector3::UNIT_Z;
        Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        camera->setPosition(eye - ahead * 130.0f + Ogre::Vector3(0, 45.0f, 0));
        camera->setOrientation(orientation * Ogre::Quaternion(Ogre::Radian(-0.2f), Ogre::Vector3::UNIT_X));
    }

    std::tuple<bool, float, float> SubmarineModule::GetLockScreen() const{
        const int locked = enemies_.Locked();
        if (locked < 0 || static_cast<size_t>(locked) >= enemy_nodes_.size() || enemy_nodes_[static_cast<size_t>(locked)] == nullptr)
            return {false, 0.0f, 0.0f};
        Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        const Ogre::Vector3 position = enemy_nodes_[static_cast<size_t>(locked)]->_getDerivedPosition();
        const Ogre::Vector4 clip = camera->getProjectionMatrix() * camera->getViewMatrix() * Ogre::Vector4(position.x, position.y, position.z, 1.0f);
        if (clip.w <= 0.0f) return {false, 0.0f, 0.0f};
        return {true, clip.x / clip.w * 0.5f + 0.5f, 0.5f - clip.y / clip.w * 0.5f};
    }

    void SubmarineModule::UpdateEnemies(){
        const float turn = static_cast<float>(Ogre::Math::TWO_PI) / 4096.0f;
        for (size_t i = 0; i < enemy_nodes_.size() && i < enemies_.Get().size(); ++ i){
            if (enemy_nodes_[i] == nullptr) continue;
            const SubmarineEnemies::Enemy& enemy = enemies_.Get()[i];
            enemy_nodes_[i]->setVisible(!enemy.gone);
            enemy_nodes_[i]->setPosition(enemy.position[0] / 4096.0f, -enemy.position[1] / 4096.0f, -enemy.position[2] / 4096.0f);
            enemy_nodes_[i]->setOrientation(
              Ogre::Quaternion(Ogre::Radian(-enemy.yaw * turn), Ogre::Vector3::UNIT_Y)
              * Ogre::Quaternion(Ogre::Radian(enemy.pitch * turn), Ogre::Vector3::UNIT_X)
              * Ogre::Quaternion(Ogre::Radian(enemy.roll * turn), Ogre::Vector3::UNIT_Z)
            );
        }
    }

    void SubmarineModule::StepTorpedoes(const uint16_t held, const SubmarineShip::Floor& floor){
        torpedoes_.Recharge();
        // SQUARE fires once for each press (0x7952c4).
        const bool fire = (held & SubmarineShip::SQUARE) != 0;
        if (fire && !fire_held_){
            const std::array<int, 3>& angles = ship_.GetAngles();
            const int pitch_sin = static_cast<int>(std::lround(std::sin(angles[0] * 2.0 * M_PI / 4096.0) * 4096.0));
            const int pitch_cos = static_cast<int>(std::lround(std::cos(angles[0] * 2.0 * M_PI / 4096.0) * 4096.0));
            const int yaw_sin = static_cast<int>(std::lround(std::sin(angles[1] * 2.0 * M_PI / 4096.0) * 4096.0));
            const int yaw_cos = static_cast<int>(std::lround(std::cos(angles[1] * 2.0 * M_PI / 4096.0) * 4096.0));
            // The ship looks along (pitch_cos * yaw_sin, -pitch_sin, pitch_cos * yaw_cos); the right is the turn of the
            // yaw, and the up is the right crossed with the front (the depth goes down).
            const std::array<int, 3> front = {(pitch_cos * yaw_sin) >> 12, -pitch_sin, (pitch_cos * yaw_cos) >> 12};
            const std::array<int, 3> right = {yaw_cos, 0, -yaw_sin};
            const std::array<int, 3> up = {
                (right[1] * front[2] - right[2] * front[1]) >> 12, (right[2] * front[0] - right[0] * front[2]) >> 12,
                (right[0] * front[1] - right[1] * front[0]) >> 12
            };
            torpedoes_.Fire(ship_.GetPosition(), right, up, angles[1], angles[0], angles[2], ship_.GetSpeed(), enemies_.Locked());
        }
        fire_held_ = fire;
        const int shift = ship_.Constant("floor_shift");
        torpedoes_.Step(enemies_, [this, &floor, shift](int x, int z){
            const std::array<int, 2> cell = SubmarineShip::Cell(x, z);
            return (floor(cell[0], cell[1]) << shift) * 4096;
        });
    }

    void SubmarineModule::PlaceMines(){
        mines_.Clear();
        if (mine_model_ < 0 || map_.empty()) return;
        const int columns = static_cast<int>(map_[0].size());
        const int rows = static_cast<int>(map_.size());
        const int shift = ship_.Constant("floor_shift");
        const std::array<int, 2> start = SubmarineShip::Cell(ship_.GetPosition()[0], ship_.GetPosition()[2]);
        mines_.Place(columns, rows, [this, shift](int column, int row){return Floor(column, row) << shift;},
          ship_.Constant("surface") >> 12, start, ship_.Constant("mine_count"), static_cast<uint32_t>(std::random_device()()));
        for (const SubmarineMines::Mine& mine : mines_.Get()){
            Ogre::SceneNode* node = CreateShip(Ship{mine_model_, {0, 0, 0}}, 5000 + mine_nodes_.size());
            if (node != nullptr){
                // The middle of the cell: the map is centred and its first row is the north.
                node->setPosition(
                  (static_cast<float>(mine.column) + 0.5f - columns / 2.0f) * SubmarineModule::CELL, -static_cast<float>(mine.depth),
                  (static_cast<float>(mine.row) + 0.5f - rows / 2.0f) * SubmarineModule::CELL
                );
            }
            mine_nodes_.push_back(node);
        }
    }

    void SubmarineModule::StepEnemyFire(const SubmarineShip::Floor& floor){
        const std::array<int, 3>& position = ship_.GetPosition();
        // The ship hits a mine (0x78f730): it takes health and the mine is gone.
        if (mines_.Hit(position) >= 0) health_ -= ship_.Constant("mine_damage");
        // The enemies shoot at the ship (0x783d40 to 0x783fb6), with the speed of half the top one.
        for (size_t i = 0; i < enemies_.Get().size(); ++ i){
            if (!enemies_.Shoots(i, position)) continue;
            const SubmarineEnemies::Enemy& enemy = enemies_.Get()[i];
            if (shots_.FireShot(enemy.position, enemy.yaw, enemy.pitch, 0, ship_.Constant("shot_speed") / 2)) enemies_.Fired(i);
        }
        SubmarineTorpedoes::Player player;
        player.position = position;
        player.alive = health_ > 0;
        const int shift = ship_.Constant("floor_shift");
        SubmarineTorpedoes::Extras extras;
        extras.player = &player;
        extras.mines = [this](const std::array<int, 3>& at){return mines_.Hit(at) >= 0;};
        shots_.Step(enemies_, [this, &floor, shift](int x, int z){
            const std::array<int, 2> cell = SubmarineShip::Cell(x, z);
            return (floor(cell[0], cell[1]) << shift) * 4096;
        }, extras);
        health_ -= player.damage;
    }

    void SubmarineModule::UpdateMines(){
        for (size_t i = 0; i < mine_nodes_.size() && i < mines_.Get().size(); ++ i)
            if (mine_nodes_[i] != nullptr) mine_nodes_[i]->setVisible(!mines_.Get()[i].destroyed);
    }

    void SubmarineModule::PlaceTorpedoes(const SubmarineTorpedoes& group, const std::vector<Ogre::SceneNode*>& nodes, const float size){
        const float turn = static_cast<float>(Ogre::Math::TWO_PI) / 4096.0f;
        for (size_t i = 0; i < nodes.size() && i < SubmarineTorpedoes::COUNT; ++ i){
            if (nodes[i] == nullptr) continue;
            const SubmarineTorpedoes::Torpedo& torpedo = group.Get()[i];
            const bool exploding = torpedo.state == SubmarineTorpedoes::MINE || torpedo.state == SubmarineTorpedoes::TIMEOUT || torpedo.state == SubmarineTorpedoes::HIT;
            nodes[i]->setVisible(torpedo.state != SubmarineTorpedoes::FREE);
            nodes[i]->setScale(Ogre::Vector3(exploding ? size * 4.0f : size));
            nodes[i]->setPosition(torpedo.position[0] / 4096.0f, -torpedo.position[1] / 4096.0f, -torpedo.position[2] / 4096.0f);
            nodes[i]->setOrientation(
              Ogre::Quaternion(Ogre::Radian(-torpedo.yaw * turn), Ogre::Vector3::UNIT_Y)
              * Ogre::Quaternion(Ogre::Radian(torpedo.pitch * turn), Ogre::Vector3::UNIT_X)
              * Ogre::Quaternion(Ogre::Radian(torpedo.roll * turn), Ogre::Vector3::UNIT_Z)
            );
        }
    }

    void SubmarineModule::UpdateTorpedoes(){
        PlaceTorpedoes(torpedoes_, torpedo_nodes_, 0.15f);
        PlaceTorpedoes(shots_, shot_nodes_, 0.1f);
        UpdateMines();
    }

    bool SubmarineModule::frameStarted(const Ogre::FrameEvent& event){
        if (!running_ || finished_) return true;
        if (EntityManager::getSingleton().IsPaused()) return true;
        const float time = ::Timer::getSingleton().GetGameFrameTime(event.timeSinceLastFrame);
        if (driving_){
            if (paused_){
                UpdateShip();
                UpdateEnemies();
                UpdateTorpedoes();
                return true;
            }
            // The game runs at 30 frames a second.
            time_ += time;
            const double step = 1.0 / 30.0;
            const uint16_t held = ReadButtons() | forced_;
            const SubmarineShip::Floor floor = [this](int column, int row){return Floor(column, row);};
            while (time_ >= step){
                time_ -= step;
                ship_.Step(held, floor);
                enemies_.Step([this, &floor](int x, int z){
                    const std::array<int, 2> cell = SubmarineShip::Cell(x, z);
                    return (floor(cell[0], cell[1]) << ship_.Constant("floor_shift")) * 4096;
                });
                enemies_.Sonar(ship_.GetPosition());
                StepTorpedoes(held, floor);
                StepEnemyFire(floor);
                ticks_ += 2;
            }
            UpdateShip();
            UpdateEnemies();
            UpdateTorpedoes();
            return true;
        }
        const InputManager& input = InputManager::getSingleton();
        if (input.IsGameEventPressed("walk_left")) yaw_ += CAMERA_TURN * time;
        if (input.IsGameEventPressed("walk_right")) yaw_ -= CAMERA_TURN * time;
        const Ogre::Vector3 ahead = Ogre::Quaternion(Ogre::Radian(yaw_), Ogre::Vector3::UNIT_Y) * -Ogre::Vector3::UNIT_Z;
        const float speed = CAMERA_SPEED;
        if (input.IsGameEventPressed("walk_up")) position_ += ahead * speed * time;
        if (input.IsGameEventPressed("walk_down")) position_ -= ahead * speed * time;
        if (input.IsGameEventPressed("R2")) pitch_ = std::min(pitch_ + CAMERA_TURN * time, 1.5f);
        if (input.IsGameEventPressed("L2")) pitch_ = std::max(pitch_ - CAMERA_TURN * time, -1.5f);
        if (input.IsGameEventPressed("R1")) position_.y += speed * time;
        if (input.IsGameEventPressed("L1")) position_.y -= speed * time;
        UpdateCamera();
        return true;
    }
}
