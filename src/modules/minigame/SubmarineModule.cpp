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
#include <cstring>
#include <random>
#include <OgreManualObject.h>
#include <OgreMaterialManager.h>
#include <OgreRoot.h>
#include <OgreSceneManager.h>
#include "common/Logger.h"
#include "engine/audio/AudioManager.h"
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

        /** The material of the trails of the torpedoes, that are half transparent. */
        const char* const RIBBON_MATERIAL = "submarine/ribbon";

        void CreateRibbonMaterial(){
            Ogre::MaterialManager& manager = Ogre::MaterialManager::getSingleton();
            if (manager.resourceExists(RIBBON_MATERIAL, RESOURCE_GROUP)) return;
            Ogre::MaterialPtr material = manager.create(RIBBON_MATERIAL, RESOURCE_GROUP);
            Ogre::Pass* pass = material->getTechnique(0)->getPass(0);
            pass->setLightingEnabled(false);
            pass->setCullingMode(Ogre::CULL_NONE);
            pass->setVertexColourTracking(Ogre::TVC_AMBIENT | Ogre::TVC_DIFFUSE);
            pass->setSceneBlending(Ogre::SBT_TRANSPARENT_ALPHA);
            pass->setDepthWriteEnabled(false);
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
            CreateRibbonMaterial();
            contact_object_ = scene->createManualObject("SubmarineContacts");
            contact_object_->setDynamic(true);
            objects_.push_back(contact_object_);
            root_->createChildSceneNode()->attachObject(contact_object_);
            ribbon_object_ = scene->createManualObject("SubmarineRibbons");
            ribbon_object_->setDynamic(true);
            objects_.push_back(ribbon_object_);
            root_->createChildSceneNode()->attachObject(ribbon_object_);
            mine_object_ = scene->createManualObject("SubmarineMines");
            mine_object_->setDynamic(true);
            objects_.push_back(mine_object_);
            root_->createChildSceneNode()->attachObject(mine_object_);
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
                // The shots of the enemies, and the mines.
                shots_.SetUp({0, 0, 0, ship_.Constant("shot_speed"), ship_.Constant("hit_damage"), ship_.Constant("trail_interval")});
                shots_.Clear();
                torpedoes_.SetUp({ship_.Constant("launcher_side"), ship_.Constant("launcher_up"), ship_.Constant("launcher_recharge"), ship_.Constant("torpedo_speed"), ship_.Constant("hit_damage"), ship_.Constant("trail_interval")});
                health_ = ship_.Constant("health");
                // The camera starts in the view of the record, with the swoop.
                previous_held_ = 0;
                shake_.Reset();
                if (camera_ready_) camera_.Start(ship_.Constant("camera"), ship_.GetAngles()[0], ship_.GetAngles()[1]);
                PlaceMines();
                StartSounds();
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
        // The shake of the screen moves the frustum.
        camera->resetFrustumExtents();
        camera->setPosition(camera_position_);
        camera->setOrientation(camera_orientation_);
        camera->setFOVy(camera_fov_);
        camera->setFarClipDistance(far_clip_);
        camera->setNearClipDistance(near_clip_);
        if (sounds_started_){
            AudioManager::getSingleton().ScriptStopSounds();
            sounds_started_ = false;
        }
        // The camera of the field, with its scroll.
        CameraManager::getSingleton().EndMovieCamera();
        DestroyScene();
    }

    void SubmarineModule::DestroyScene(){
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        for (Ogre::MovableObject* object : objects_) scene->destroyMovableObject(object);
        objects_.clear();
        terrain_object_ = nullptr;
        if (root_ != nullptr){
            root_->removeAndDestroyAllChildren();
            scene->destroySceneNode(root_);
            root_ = nullptr;
        }
        ship_node_ = nullptr;
        enemy_nodes_.clear();
        ribbon_object_ = nullptr;
        contact_object_ = nullptr;
        mine_object_ = nullptr;
        driving_ = false;
    }

    void SubmarineModule::CreateMap(){
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        terrain_object_ = scene->createManualObject("SubmarineMap");
        terrain_object_->setDynamic(true);
        objects_.push_back(terrain_object_);
        root_->createChildSceneNode()->attachObject(terrain_object_);
        terrain_window_ = {-1, -1};
        UpdateTerrain();
    }

    void SubmarineModule::UpdateTerrain(){
        if (terrain_object_ == nullptr) return;
        const std::array<int, 3> position = ship_ready_ ? ship_.GetPosition() : std::array<int, 3>{0, 0, 0};
        const SubmarineTerrain::Window window = terrain_.GetWindow(position[0], position[2]);
        if (window.column == terrain_window_.column && window.row == terrain_window_.row) return;
        terrain_window_ = window;
        terrain_object_->clear();
        const int size = terrain_.GetWindowSize();
        if (size <= 0 || map_.empty()) return;
        // The vertices of the window, from its first row and column (0x796340).
        terrain_object_->begin(COLOUR_MATERIAL, Ogre::RenderOperation::OT_TRIANGLE_LIST, RESOURCE_GROUP);
        for (int i = 0; i <= size; ++ i){
            for (int j = 0; j <= size; ++ j){
                const int row = window.row + i;
                const int column = window.column + j;
                int digit = 0;
                if (row < static_cast<int>(map_.size()) && column < static_cast<int>(map_[row].size()))
                    digit = std::max(0, std::min(9, map_[row][column] - '0'));
                const SubmarineTerrain::Vertex vertex = terrain_.GetVertex(digit, column, row);
                // ff7.exe has y down and z the other way: x stays, y and z turn around.
                terrain_object_->position(vertex.x, -vertex.depth, -vertex.z);
                terrain_object_->colour(vertex.colour[0] / 255.0f, vertex.colour[1] / 255.0f, vertex.colour[2] / 255.0f);
            }
        }
        for (const std::array<int, 3>& triangle : terrain_.GetTriangles())
            terrain_object_->triangle(triangle[0], triangle[1], triangle[2]);
        terrain_object_->end();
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
        UpdateTerrain();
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
        Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        if (camera_ready_){
            // 0x78e310: the camera looks along its angles, from the distance of the view behind the ship.
            const std::array<int, 3>& view = camera_.GetAngles();
            const Ogre::Quaternion look =
              Ogre::Quaternion(Ogre::Radian(-view[1] * turn), Ogre::Vector3::UNIT_Y)
              * Ogre::Quaternion(Ogre::Radian(view[0] * turn), Ogre::Vector3::UNIT_X)
              * Ogre::Quaternion(Ogre::Radian(view[2] * turn), Ogre::Vector3::UNIT_Z);
            const float distance = static_cast<float>(camera_.GetDistance());
            camera->setPosition(eye - look * -Ogre::Vector3::UNIT_Z * distance);
            camera->setOrientation(look);
            // The projection distance is for a screen of 240 lines, as in the battles.
            camera->setFOVy(Ogre::Radian(2.0f * Ogre::Math::ATan(120.0f / static_cast<float>(std::max(camera_.GetLens(), 1))).valueRadians()));
            // From inside the ship (the view without distance) the model is not seen.
            if (ship_node_ != nullptr) ship_node_->setVisible(camera_.GetDistance() >= 64);
            // The screen shakes (0x7741e6 moves the centre of the projection by the offset of the shake, in pixels of a
            // screen of 640 by 480): the frustum moves the other way.
            camera->resetFrustumExtents();
            const std::array<int, 2>& shake = shake_.GetOffset();
            if (shake[0] != 0 || shake[1] != 0){
                const float near_plane = camera->getNearClipDistance();
                const float half_height = near_plane * Ogre::Math::Tan(camera->getFOVy() * 0.5f);
                const float half_width = half_height * camera->getAspectRatio();
                const float x = -2.0f * shake[0] / 640.0f * half_width;
                const float y = 2.0f * shake[1] / 480.0f * half_height;
                camera->setFrustumExtents(-half_width + x, half_width + x, half_height + y, -half_height + y);
            }
        }
        else{
            const Ogre::Vector3 ahead = orientation * -Ogre::Vector3::UNIT_Z;
            camera->setPosition(eye - ahead * 130.0f + Ogre::Vector3(0, 45.0f, 0));
            camera->setOrientation(orientation * Ogre::Quaternion(Ogre::Radian(-0.2f), Ogre::Vector3::UNIT_X));
        }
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
            // The game only draws an enemy that the sonar shows and that is in range, or one that is sinking (0x7845ab).
            enemy_nodes_[i]->setVisible(!enemy.gone && (enemy.sinking || (enemy.in_range && enemy.lock != SubmarineEnemies::NONE)));
            enemy_nodes_[i]->setPosition(enemy.position[0] / 4096.0f, -enemy.position[1] / 4096.0f, -enemy.position[2] / 4096.0f);
            enemy_nodes_[i]->setOrientation(
              Ogre::Quaternion(Ogre::Radian(-enemy.yaw * turn), Ogre::Vector3::UNIT_Y)
              * Ogre::Quaternion(Ogre::Radian(enemy.pitch * turn), Ogre::Vector3::UNIT_X)
              * Ogre::Quaternion(Ogre::Radian(enemy.roll * turn), Ogre::Vector3::UNIT_Z)
            );
        }
    }

    void SubmarineModule::UpdateContacts(){
        if (contact_object_ == nullptr) return;
        contact_object_->clear();
        if (!ship_ready_) return;
        const auto colour = [this](const int lock){
            const char* name = "contact_white";
            if (lock == SubmarineEnemies::LOCKED) name = "contact_red";
            else if (lock == SubmarineEnemies::LOCKABLE) name = "contact_yellow";
            else if (lock == SubmarineEnemies::FADING) name = "contact_dark";
            else if (lock == SubmarineEnemies::PING) name = "contact_green";
            const uint32_t value = static_cast<uint32_t>(ship_.Constant(name));
            return Ogre::ColourValue(((value >> 16) & 0xff) / 255.0f, ((value >> 8) & 0xff) / 255.0f, (value & 0xff) / 255.0f);
        };
        Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        const Ogre::Vector3 right = camera->getDerivedRight();
        const Ogre::Vector3 up = camera->getDerivedUp();
        const Ogre::Vector3 forward = camera->getDerivedDirection();
        // A pixel of the screen of the game (480 pixels high) in units at a distance from the camera.
        const float pixel = 2.0f * Ogre::Math::Tan(camera->getFOVy() * 0.5f) / 480.0f;
        const std::array<int, 3>& ship = ship_.GetPosition();
        bool started = false;
        struct Pole{
            Ogre::Vector3 top;
            Ogre::Vector3 bottom;
            Ogre::ColourValue colour;
        };
        std::vector<Pole> poles;
        for (const SubmarineEnemies::Enemy& enemy : enemies_.Get()){
            if (enemy.gone || enemy.lock == SubmarineEnemies::NONE) continue;
            const Ogre::Vector3 at(enemy.position[0] / 4096.0f, -enemy.position[1] / 4096.0f, -enemy.position[2] / 4096.0f);
            const float depth = (at - camera->getDerivedPosition()).dotProduct(forward);
            if (depth <= 1.0f) continue;
            if (!started){
                contact_object_->begin(COLOUR_MATERIAL, Ogre::RenderOperation::OT_LINE_LIST, RESOURCE_GROUP);
                started = true;
            }
            const Ogre::ColourValue mark = colour(enemy.lock);
            // The size of the square (0x784d9a to 0x784dd4): its half side in pixels gets smaller with the distance.
            const double dx = (enemy.position[0] - ship[0]) / 4096.0;
            const double dy = (enemy.position[1] - ship[1]) / 4096.0;
            const double dz = (enemy.position[2] - ship[2]) / 4096.0;
            int steps = static_cast<int>(std::sqrt(dx * dx + dy * dy + dz * dz) / std::max(1, ship_.Constant("contact_divisor")));
            if (steps < ship_.Constant("contact_least")) steps = ship_.Constant("contact_least");
            if (steps > ship_.Constant("contact_greatest")) steps = ship_.Constant("contact_far");
            const float half = static_cast<float>(ship_.Constant("contact_base") - steps + ship_.Constant("contact_add")) * pixel * depth;
            const Ogre::Vector3 corners[4] = {
                at - right * half - up * half, at - right * half + up * half, at + right * half + up * half, at + right * half - up * half
            };
            for (int i = 0; i < 4; ++ i){
                contact_object_->position(corners[i]);
                contact_object_->colour(mark);
                contact_object_->position(corners[(i + 1) % 4]);
                contact_object_->colour(mark);
            }
            // The bar down from the contact to the depth that the game says (0x7851b0).
            if (static_cast<float>(ship_.Constant("contact_pole")) > enemy.position[1] / 4096.0f){
                poles.push_back({at, Ogre::Vector3(at.x, -static_cast<float>(ship_.Constant("contact_pole")), at.z), mark});
            }
        }
        if (started) contact_object_->end();
        // The white bar from the ship down to the floor of its cell (0x79032e): when the ship is above the floor, a bar
        // two pixels wide goes from the floor up to the depth of the ship, in the views where the ship is not at the
        // camera.
        {
            const std::array<int, 2> cell = SubmarineShip::Cell(ship[0], ship[2]);
            const double floor_depth = static_cast<double>(Floor(cell[0], cell[1]) << ship_.Constant("floor_shift"));
            if (ship[1] / 4096.0 < floor_depth){
                const float x = ship[0] / 4096.0f;
                const float z = -ship[2] / 4096.0f;
                poles.push_back({
                  Ogre::Vector3(x, -ship[1] / 4096.0f, z), Ogre::Vector3(x, -static_cast<float>(floor_depth), z),
                  Ogre::ColourValue::White
                });
            }
        }
        if (poles.empty()) return;
        // The game draws the bar as a quad two pixels wide of its screen of 640 by 480 (0x7853f5 adds twice the scale of
        // the point to its x), and not as a line of the video card, which is one pixel wide.
        contact_object_->begin(COLOUR_MATERIAL, Ogre::RenderOperation::OT_TRIANGLE_LIST, RESOURCE_GROUP);
        uint32_t index = 0;
        for (const Pole& pole : poles){
            const float top_width = 2.0f * pixel * std::max(1.0f, (pole.top - camera->getDerivedPosition()).dotProduct(forward));
            const float bottom_width = 2.0f * pixel * std::max(1.0f, (pole.bottom - camera->getDerivedPosition()).dotProduct(forward));
            const Ogre::Vector3 points[4] = {
                pole.top, pole.bottom, pole.bottom + right * bottom_width, pole.top + right * top_width
            };
            for (const Ogre::Vector3& point : points){
                contact_object_->position(point);
                contact_object_->colour(pole.colour);
            }
            contact_object_->triangle(index, index + 1, index + 2);
            contact_object_->triangle(index, index + 2, index + 3);
            index += 4;
        }
        contact_object_->end();
    }

    std::array<int, 3> SubmarineModule::ShipFront() const{
        const std::array<int, 3>& angles = ship_.GetAngles();
        const int pitch_sin = static_cast<int>(std::lround(std::sin(angles[0] * 2.0 * M_PI / 4096.0) * 4096.0));
        const int pitch_cos = static_cast<int>(std::lround(std::cos(angles[0] * 2.0 * M_PI / 4096.0) * 4096.0));
        const int yaw_sin = static_cast<int>(std::lround(std::sin(angles[1] * 2.0 * M_PI / 4096.0) * 4096.0));
        const int yaw_cos = static_cast<int>(std::lround(std::cos(angles[1] * 2.0 * M_PI / 4096.0) * 4096.0));
        // The ship looks along (pitch_cos * yaw_sin, -pitch_sin, pitch_cos * yaw_cos), as 0x78f37c puts in 0x978a24.
        return {(pitch_cos * yaw_sin) >> 12, -pitch_sin, (pitch_cos * yaw_cos) >> 12};
    }

    void SubmarineModule::StepTorpedoes(const uint16_t held, const SubmarineShip::Floor& floor){
        torpedoes_.Recharge();
        // SQUARE fires once for each press (0x7952c4).
        const bool fire = (held & SubmarineShip::SQUARE) != 0;
        if (fire && !fire_held_){
            const std::array<int, 3>& angles = ship_.GetAngles();
            const int yaw_sin = static_cast<int>(std::lround(std::sin(angles[1] * 2.0 * M_PI / 4096.0) * 4096.0));
            const int yaw_cos = static_cast<int>(std::lround(std::cos(angles[1] * 2.0 * M_PI / 4096.0) * 4096.0));
            // The ship looks along the front; the right is the turn of the yaw, and the up is the right crossed with the
            // front (the depth goes down).
            const std::array<int, 3> front = ShipFront();
            const std::array<int, 3> right = {yaw_cos, 0, -yaw_sin};
            const std::array<int, 3> up = {
                (right[1] * front[2] - right[2] * front[1]) >> 12, (right[2] * front[0] - right[0] * front[2]) >> 12,
                (right[0] * front[1] - right[1] * front[0]) >> 12
            };
            if (torpedoes_.Fire(ship_.GetPosition(), right, up, angles[1], angles[0], angles[2], ship_.GetSpeed(), enemies_.Locked()))
                launched_ = true;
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
        mine_columns_ = columns;
        mine_rows_ = rows;
        mine_frames_ = 0;
    }

    void SubmarineModule::StepEnemyFire(const SubmarineShip::Floor& floor){
        const std::array<int, 3>& position = ship_.GetPosition();
        // The ship hits a mine (0x78f730): it takes health and the mine is gone.
        if (mines_.Hit(position) >= 0){
            health_ -= ship_.Constant("mine_damage");
            shake_.Hit(shake_.GetMine());
            ship_mine_hit_ = true;
        }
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
        // Each shot that hits shakes the screen (0x793421).
        if (player.damage > 0 && ship_.Constant("hit_damage") > 0) shake_.Hit(player.damage / ship_.Constant("hit_damage"));
    }

    std::string SubmarineModule::SoundName(const char* constant) const{
        return std::to_string(ship_.Constant(constant) - 1);
    }

    void SubmarineModule::StartSounds(){
        AudioManager& audio = AudioManager::getSingleton();
        // The volumes of the channels (0x775548): the effects on the first and the fourth, the loops on the others.
        const int effects = ship_.Constant("sound_volume_effects");
        const int loops = ship_.Constant("sound_volume_loops");
        audio.ScriptSetChannelVolume(1, effects, 0);
        audio.ScriptSetChannelVolume(2, loops, 0);
        audio.ScriptSetChannelVolume(3, loops, 0);
        audio.ScriptSetChannelVolume(4, effects, 0);
        const int centre = ship_.Constant("sound_pan_centre");
        audio.ScriptPlayChannelSound(SoundName("sound_enemies").c_str(), 2, centre);
        audio.ScriptPlayChannelSound(SoundName("sound_shots").c_str(), 3, centre);
        audio.ScriptPlayChannelSound(SoundName("sound_sonar").c_str(), 1, centre);
        launched_ = false;
        ship_mine_hit_ = false;
        ended_ = false;
        alarm_playing_ = false;
        sounds_started_ = true;
    }

    int SubmarineModule::GetAlarmVolume() const{
        if (!ship_ready_) return 0;
        // The lights of the corner, and of the middle (the unused one is never raised).
        const int warnings = GetWarnings();
        int volume = 0;
        if ((warnings & 0x1000) != 0) volume += ship_.Constant("alarm_add_corner");
        if ((warnings & 0x2000) != 0) volume += ship_.Constant("alarm_add_first");
        if ((warnings & 0x4000) != 0) volume += ship_.Constant("alarm_add_second");
        return std::min(volume, ship_.Constant("alarm_max"));
    }

    void SubmarineModule::EndSounds(){
        if (!sounds_started_ || ended_) return;
        ended_ = true;
        // All the channels fade to nothing (0xb9, in sixtieths of a second).
        AudioManager::getSingleton().ScriptSetChannelVolume(0, 0, ship_.Constant("music_fade") / 60.0f);
    }

    void SubmarineModule::SetLoop(const int channel, const int cutoff, const std::vector<std::pair<int, int>>& near){
        AudioManager& audio = AudioManager::getSingleton();
        const int centre = ship_.Constant("sound_pan_centre");
        // Each thing within the cutoff counts with how near it is; its side moves the pan by the same weight.
        int count = 0;
        long long squares = 0;
        long long pan = 0;
        for (const std::pair<int, int>& thing : near){
            const int nearness = cutoff - thing.first;
            if (nearness < 0) continue;
            ++ count;
            squares += static_cast<long long>(nearness) * nearness;
            const double side = std::max(-1.0, std::min(1.0, thing.second / 4096.0));
            const int amount = static_cast<int>(2048.0 * std::sin(std::fabs(side) * M_PI / 2.0));
            pan += static_cast<long long>(side < 0 ? -amount : amount) * nearness;
        }
        // The times of the sound commands are in sixtieths of a second.
        if (count == 0){
            audio.ScriptSetChannelVolume(channel, 1, 8.0f / 60.0f);
            audio.ScriptSetChannelPan(channel, centre, 2.0f / 60.0f);
            return;
        }
        const int volume = std::max(1, std::min(127, static_cast<int>(((squares / 256) / count) >> 2)));
        const int placed = std::max(-64, std::min(63, static_cast<int>(((pan / 256) / count) >> 5))) + centre;
        audio.ScriptSetChannelVolume(channel, volume, 2.0f / 60.0f);
        audio.ScriptSetChannelPan(channel, placed, 2.0f / 60.0f);
    }

    void SubmarineModule::UpdateSounds(){
        if (!sounds_started_) return;
        AudioManager& audio = AudioManager::getSingleton();
        const int centre = ship_.Constant("sound_pan_centre");
        // The one sounds: the pulse of the sonar on the first channel, the others on the fourth.
        if (enemies_.TakePulses() > 0)
            audio.ScriptPlayChannelSound(SoundName("sound_sonar").c_str(), 1, centre);
        if (launched_)
            audio.ScriptPlayChannelSound(SoundName("sound_launch").c_str(), 4, centre);
        launched_ = false;
        if (torpedoes_.TakeHits() + shots_.TakeHits() > 0)
            audio.ScriptPlayChannelSound(SoundName("sound_hit").c_str(), 4, centre);
        if (torpedoes_.TakeMineHits() + shots_.TakeMineHits() > 0 || ship_mine_hit_)
            audio.ScriptPlayChannelSound(SoundName("sound_mine").c_str(), 4, centre);
        ship_mine_hit_ = false;
        // After the end of the mission the loops and the alarm are left alone while the channels fade.
        if (ended_) return;
        // The alarm (0x788e22 to 0x788e83): it plays while there is a light on, with the volume that they add.
        const int alarm = GetAlarmVolume();
        if (alarm > 0){
            audio.ScriptSetChannelVolume(5, alarm, 0);
            if (!alarm_playing_){
                audio.ScriptPlayChannelSound(SoundName("alarm_sound").c_str(), 5, ship_.Constant("alarm_pan"));
                alarm_playing_ = true;
            }
        }
        else if (alarm_playing_){
            audio.ScriptStopChannel(5);
            alarm_playing_ = false;
        }
        // The loops follow what is near: the distance and the side (the component along the right of the ship).
        const std::array<int, 3>& position = ship_.GetPosition();
        const std::array<int, 3>& angles = ship_.GetAngles();
        const int yaw_sin = static_cast<int>(std::lround(std::sin(angles[1] * 2.0 * M_PI / 4096.0) * 4096.0));
        const int yaw_cos = static_cast<int>(std::lround(std::cos(angles[1] * 2.0 * M_PI / 4096.0) * 4096.0));
        const std::array<int, 3> right = {yaw_cos, 0, -yaw_sin};
        const auto place = [&position, &right](const std::array<int, 3>& at){
            const double dx = (at[0] - position[0]) / 4096.0;
            const double dy = (at[1] - position[1]) / 4096.0;
            const double dz = (at[2] - position[2]) / 4096.0;
            const double distance = std::sqrt(dx * dx + dy * dy + dz * dz);
            // The right of the ship has a length of 4096, so the side is a number between -1 and 1, given in 1/4096.
            const double side = distance > 0 ? (dx * right[0] + dy * right[1] + dz * right[2]) / (distance * 4096.0) : 0;
            return std::pair<int, int>(static_cast<int>(distance), static_cast<int>(side * 4096.0));
        };
        std::vector<std::pair<int, int>> enemies;
        for (const SubmarineEnemies::Enemy& enemy : enemies_.Get()){
            if (enemy.gone || enemy.lock == 0) continue;
            enemies.push_back(place(enemy.position));
        }
        SetLoop(2, ship_.Constant("sound_near_enemy"), enemies);
        std::vector<std::pair<int, int>> shots;
        const auto add = [&shots, &place](const SubmarineTorpedoes& group){
            for (const SubmarineTorpedoes::Torpedo& torpedo : group.Get()){
                if ((torpedo.state & (SubmarineTorpedoes::GUIDED | SubmarineTorpedoes::STRAIGHT)) == 0) continue;
                shots.push_back(place(torpedo.position));
            }
        };
        add(torpedoes_);
        add(shots_);
        SetLoop(3, ship_.Constant("sound_near_shot"), shots);
    }

    void SubmarineModule::UpdateMines(){
        if (mine_object_ == nullptr) return;
        mine_object_->clear();
        if (mine_model_ < 0 || mine_model_ >= static_cast<int>(models_.size())) return;
        const Model& model = models_[mine_model_];
        // The alpha of the colours of the mines goes down from the start value by a number of bits of the counter of
        // the frames and comes back up when it passes zero (0x7917e6 to 0x7917f0, 0x790905).
        const uint32_t fade = static_cast<uint32_t>(ship_.Constant("mine_fade_start")) - (mine_frames_ << ship_.Constant("mine_fade_shift"));
        // In the view of the map (0x978a68) the mines have a fixed alpha and no column (0x7908f6, 0x791854): the game
        // draws the column only in the other views.
        const bool map = camera_ready_ && camera_.IsMap();
        const float alpha = map ? static_cast<float>(ship_.Constant("mine_map_alpha")) / 255.0f : static_cast<float>(fade & 0xff) / 255.0f;
        ++ mine_frames_;
        // The column goes from the depth of the mine rounded up to a cell to a depth that is a float of the exe.
        const uint32_t bottom_bits = static_cast<uint32_t>(ship_.Constant("mine_column_bottom"));
        float bottom;
        std::memcpy(&bottom, &bottom_bits, 4);
        const uint32_t colour_bits = static_cast<uint32_t>(ship_.Constant("mine_colour"));
        const Ogre::ColourValue column_top(((colour_bits >> 16) & 0xff) / 255.0f, ((colour_bits >> 8) & 0xff) / 255.0f, (colour_bits & 0xff) / 255.0f, alpha);
        Ogre::ColourValue column_bottom = column_top;
        column_bottom.a = 0.0f;
        // A mine is drawn only while the sonar shows it (0x7907ce, 0x790b78 to 0x790bb0): it is nearer than the range
        // and the pulse passed it not more than the window ago.
        const std::array<int, 3>& ship = ship_.GetPosition();
        bool begun = false;
        uint32_t vertices = 0;
        for (const SubmarineMines::Mine& mine : mines_.Get()){
            if (mine.destroyed) continue;
            const float x = (static_cast<float>(mine.column) + 0.5f - mine_columns_ / 2.0f) * SubmarineModule::CELL;
            const float z = (static_cast<float>(mine.row) + 0.5f - mine_rows_ / 2.0f) * SubmarineModule::CELL;
            const double dx = x - ship[0] / 4096.0;
            const double dy = mine.depth - ship[1] / 4096.0;
            // The position of the mine is in the axes of the scene, where z goes the other way than in the game.
            const double dz = -z - ship[2] / 4096.0;
            const int distance = static_cast<int>(std::sqrt(dx * dx + dy * dy + dz * dz));
            const int behind = enemies_.PulseRadius() - distance;
            if (distance >= enemies_.Range() || behind < 0 || behind > enemies_.Window()) continue;
            if (!begun){
                mine_object_->begin(RIBBON_MATERIAL, Ogre::RenderOperation::OT_TRIANGLE_LIST, RESOURCE_GROUP);
                begun = true;
            }
            const Ogre::Vector3 centre(x, -static_cast<float>(mine.depth), z);
            for (size_t t = 0; t + 2 < model.triangles.size(); t += 3){
                for (size_t corner = 0; corner < 3; ++ corner){
                    const size_t point = static_cast<size_t>(model.triangles[t + corner]);
                    mine_object_->position(centre + (point < model.points.size() ? model.points[point] : Ogre::Vector3::ZERO));
                    Ogre::ColourValue colour = t + corner < model.colours.size() ? model.colours[t + corner] : Ogre::ColourValue::White;
                    colour.a = alpha;
                    mine_object_->colour(colour);
                    mine_object_->index(vertices ++);
                }
            }
            if (map) continue;
            const float top = -static_cast<float>(((mine.depth >> 6) << 6) + ship_.Constant("mine_column_top"));
            const float x0 = (static_cast<float>(mine.column) - mine_columns_ / 2.0f) * SubmarineModule::CELL;
            const float z0 = (static_cast<float>(mine.row) - mine_rows_ / 2.0f) * SubmarineModule::CELL;
            const float xs[5] = {x0, x0, x0 + SubmarineModule::CELL, x0 + SubmarineModule::CELL, x0};
            const float zs[5] = {z0, z0 + SubmarineModule::CELL, z0 + SubmarineModule::CELL, z0, z0};
            for (int side = 0; side < 4; ++ side){
                mine_object_->position(xs[side], top, zs[side]);
                mine_object_->colour(column_top);
                mine_object_->position(xs[side + 1], top, zs[side + 1]);
                mine_object_->colour(column_top);
                mine_object_->position(xs[side], -bottom, zs[side]);
                mine_object_->colour(column_bottom);
                mine_object_->position(xs[side + 1], -bottom, zs[side + 1]);
                mine_object_->colour(column_bottom);
                mine_object_->triangle(vertices, vertices + 1, vertices + 2);
                mine_object_->triangle(vertices + 1, vertices + 3, vertices + 2);
                vertices += 4;
            }
        }
        if (begun) mine_object_->end();
    }

    void SubmarineModule::AddRibbons(const SubmarineTorpedoes& group){
        const float turn = static_cast<float>(Ogre::Math::TWO_PI) / 4096.0f;
        // The colours of the game (0x782a33): ARGB, in sets of four for each state, the first of them is the one of
        // the head of the trail. The first six of them also are the colours along the trail.
        const auto colour = [this](const int index){
            const uint32_t value = static_cast<uint32_t>(ship_.Constant("trail_colour_" + std::to_string(index)));
            return Ogre::ColourValue(
              ((value >> 16) & 0xff) / 255.0f, ((value >> 8) & 0xff) / 255.0f, (value & 0xff) / 255.0f, ((value >> 24) & 0xff) / 255.0f
            );
        };
        // The width of the ribbon is the vector 4096 long that the angles give, shifted (0x793971).
        const float width = 4096.0f / static_cast<float>(1 << ship_.Constant("trail_shift"));
        for (const SubmarineTorpedoes::Torpedo& torpedo : group.Get()){
            if (torpedo.state == SubmarineTorpedoes::FREE) continue;
            int head = 8;
            if (torpedo.state == SubmarineTorpedoes::GUIDED) head = 0;
            else if (torpedo.state == SubmarineTorpedoes::STRAIGHT) head = 4;
            else if (torpedo.state == SubmarineTorpedoes::HIT) head = 12;
            else if (torpedo.state == SubmarineTorpedoes::MINE) head = 16;
            std::array<Ogre::ColourValue, SubmarineTorpedoes::HISTORY + 1> colours;
            for (size_t k = 0; k < colours.size(); ++ k) colours[k] = colour(static_cast<int>(k));
            colours[0] = colours[1] = colour(head);
            // The wing of the torpedo, turned by its roll around its heading.
            const Ogre::Quaternion orientation =
              Ogre::Quaternion(Ogre::Radian(-torpedo.yaw * turn), Ogre::Vector3::UNIT_Y)
              * Ogre::Quaternion(Ogre::Radian(torpedo.pitch * turn), Ogre::Vector3::UNIT_X)
              * Ogre::Quaternion(Ogre::Radian(torpedo.roll * turn), Ogre::Vector3::UNIT_Z);
            const Ogre::Vector3 wing = orientation * Ogre::Vector3::UNIT_X * width;
            std::array<Ogre::Vector3, SubmarineTorpedoes::HISTORY + 1> points;
            const auto place = [](const std::array<int, 3>& position){
                return Ogre::Vector3(position[0] / 4096.0f, -position[1] / 4096.0f, -position[2] / 4096.0f);
            };
            points[0] = place(torpedo.position);
            for (size_t k = 0; k < SubmarineTorpedoes::HISTORY; ++ k) points[k + 1] = place(torpedo.history[k]);
            for (size_t k = 0; k < SubmarineTorpedoes::HISTORY; ++ k){
                const uint32_t base = ribbon_vertices_;
                for (size_t end = 0; end < 2; ++ end){
                    for (const float side : {1.0f, -1.0f}){
                        ribbon_object_->position(points[k + end] + wing * side);
                        ribbon_object_->colour(colours[k + end]);
                    }
                }
                ribbon_object_->triangle(base, base + 1, base + 2);
                ribbon_object_->triangle(base + 1, base + 3, base + 2);
                ribbon_vertices_ += 4;
            }
        }
    }

    void SubmarineModule::UpdateTorpedoes(){
        if (ribbon_object_ != nullptr){
            ribbon_object_->clear();
            ribbon_vertices_ = 0;
            const auto flying = [](const SubmarineTorpedoes& group){
                for (const SubmarineTorpedoes::Torpedo& torpedo : group.Get()) if (torpedo.state != SubmarineTorpedoes::FREE) return true;
                return false;
            };
            if (flying(torpedoes_) || flying(shots_)){
                ribbon_object_->begin(RIBBON_MATERIAL, Ogre::RenderOperation::OT_TRIANGLE_LIST, RESOURCE_GROUP);
                AddRibbons(torpedoes_);
                AddRibbons(shots_);
                ribbon_object_->end();
            }
        }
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
                UpdateContacts();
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
                ship_.SetTilting(!camera_ready_ || camera_.Tilts());
                ship_.Step(held, floor);
                if (camera_ready_){
                    // The ship that lifts its nose takes the camera with it, then the camera moves (0x78ee5b).
                    if (ship_.GetPitchNudge() != 0 || ship_.IsPitchSnapped())
                        camera_.Nudge(ship_.GetPitchNudge(), ship_.IsPitchSnapped(), ship_.GetAngles()[0]);
                    camera_.Step(static_cast<uint16_t>(held & ~previous_held_), held, ship_.GetAngles()[0], ship_.GetAngles()[1], ship_.GetTilt());
                }
                previous_held_ = held;
                shake_.Step();
                enemies_.Step([this, &floor](int x, int z){
                    const std::array<int, 2> cell = SubmarineShip::Cell(x, z);
                    return (floor(cell[0], cell[1]) << ship_.Constant("floor_shift")) * 4096;
                });
                const std::array<int, 3> front = ShipFront();
                enemies_.Sonar(ship_.GetPosition(), &front);
                StepTorpedoes(held, floor);
                StepEnemyFire(floor);
                UpdateSounds();
                ticks_ += 2;
            }
            UpdateShip();
            UpdateEnemies();
            UpdateContacts();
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
