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
#include <iomanip>
#include <sstream>
#include <OgreEntity.h>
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
#include "modules/minigame/SnowboardModule.h"

template<> VGears::SnowboardModule* Ogre::Singleton<VGears::SnowboardModule>::msSingleton = nullptr;

namespace VGears{

    namespace{

        const char* const RESOURCE_GROUP = "MINIGAME_MODELS";
        const char* const COLOUR_MATERIAL = "snowboard/colour";
        /** Blocks in each piece of the slope. */
        const size_t PIECE_BLOCKS = 8;
        /** Kind of the blocks where a track forks. */
        const int FORK = 3;
        /** Rows of points between the first rows of two blocks. */
        const int BLOCK_ROWS = SnowboardCourse::SIDE - 1;
        const int MIDDLE_COLUMN = SnowboardCourse::SIDE / 2;
        /** The camera that looks at the course: how fast it goes, how high it is and how far ahead it looks. */
        const float CAMERA_ROWS_PER_SECOND = 6.0f;
        const float CAMERA_HEIGHT = 600.0f;
        const float CAMERA_LOOK_AHEAD = 12.0f;
        const float NEAR_CLIP = 16.0f;
        const float FAR_CLIP = 30000.0f;
    }

    SnowboardModule::~SnowboardModule(){
        // The scene may be gone already, so nothing of it is touched.
        if (running_) Ogre::Root::getSingleton().removeFrameListener(this);
    }

    void SnowboardModule::Clear(){
        course_.Clear();
        course_objects_.Clear();
        ride_constants_ = SnowboardRide::Constants();
        ride_tables_ = SnowboardRide::Tables();
        rider_ = SnowboardRide::Rider();
        rider_objects_.clear();
        pole_ = 0;
        pole_points_.clear();
        sky_settings_ = SnowboardSky::Settings();
    }

    bool SnowboardModule::Restart(){
        // 0x71a296 starts the race again (0x71c1d5) on the same course.
        if (!running_ || !riding_) return false;
        finished_ = false;
        paused_ = false;
        time_ = 0;
        race_time_ = 0;
        timing_ = false;
        timed_course_ = 0;
        frame_ = 0;
        ride_.Start(static_cast<unsigned int>(std::rand()));
        course_objects_.Start(models_ == "ev");
        UpdateObjects();
        UpdateRide();
        return true;
    }

    void SnowboardModule::UseVertexColours(){
        // The materials have no lighting, so the polygons take the colours of their vertices. With the shaders that
        // replace the fixed pipeline (Android) the colours of the vertices are ignored unless the material says that
        // they are tracked, and the slope was a plain white.
        Ogre::MaterialManager& manager = Ogre::MaterialManager::getSingleton();
        Ogre::ResourceManager::ResourceMapIterator materials = manager.getResourceIterator();
        while (materials.hasMoreElements()){
            Ogre::MaterialPtr material = std::static_pointer_cast<Ogre::Material>(materials.getNext());
            if (material->getGroup() != RESOURCE_GROUP || material->getName().compare(0, 10, "snowboard/") != 0) continue;
            for (unsigned short t = 0; t < material->getNumTechniques(); ++ t){
                Ogre::Technique* technique = material->getTechnique(t);
                for (unsigned short p = 0; p < technique->getNumPasses(); ++ p)
                    technique->getPass(p)->setVertexColourTracking(Ogre::TVC_AMBIENT | Ogre::TVC_DIFFUSE);
            }
        }
    }

    bool SnowboardModule::Start(const std::string& models){
        Stop();
        if (!course_.IsComplete()) return false;
        models_ = models;
        if (!Ogre::ResourceGroupManager::getSingleton().resourceExists(RESOURCE_GROUP, "snowboard_" + models_ + "_000.mesh"))
            return false;
        UseVertexColours();
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        root_ = scene->getRootSceneNode()->createChildSceneNode("Snowboard");
        running_ = true;
        try{
            for (int track = 0; track < static_cast<int>(course_.GetTracks().size()); ++ track){
                CreateSlope(track);
                CreateScenery(track);
            }
        }
        catch (const Ogre::Exception& exception){
            LOG_ERROR("Could not create the snowboard course: " + exception.getDescription());
            DestroyScene();
            running_ = false;
            return false;
        }
        track_ = 0;
        rows_ = 0;
        finished_ = false;
        time_ = 0;
        race_time_ = 0;
        timing_ = false;
        timed_course_ = 0;
        frame_ = 0;
        riding_ = ride_.SetUp(course_, ride_tables_, ride_constants_, rider_, models_ == "ev")
          && rider_objects_.size() == rider_.poses[0].size();
        if (riding_){
            ride_.Start(static_cast<unsigned int>(std::rand()));
            // 0x71ff38: the sounds stop and the channels go back to their full volume.
            AudioManager::getSingleton().ScriptStopSounds();
            AudioManager::getSingleton().ScriptSetChannelVolume(0, 127, 0);
            loop_sound_ = 0;
            loop_volume_ = -1;
            course_objects_.Start(models_ == "ev");
            try{
                CreateObjects();
                CreateRider();
            }
            catch (const Ogre::Exception& exception){
                LOG_ERROR("Could not create the snowboard rider: " + exception.getDescription());
                riding_ = false;
            }
        }
        else LOG_WARNING("The snowboard data has no ride (installed by an older version): the course is only shown.");

        Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        camera_position_ = camera->getPosition();
        camera_orientation_ = camera->getOrientation();
        camera_fov_ = camera->getFOVy();
        // The scroll of the field background moves the projection of the camera while the field is there: the
        // race has to be drawn without it, with the camera it sets in each frame.
        CameraManager::getSingleton().SetMovieCamera(camera_position_, camera_orientation_, camera_fov_);
        far_clip_ = camera->getFarClipDistance();
        camera->setFarClipDistance(FAR_CLIP);
        near_clip_ = camera->getNearClipDistance();
        camera->setNearClipDistance(NEAR_CLIP);
        try{
            sky_.Create(sky_settings_, RESOURCE_GROUP);
        }
        catch (const Ogre::Exception& exception){
            // The course can be shown without it.
            LOG_ERROR("Could not create the sky of the snowboard course: " + exception.getDescription());
        }
        Ogre::Root::getSingleton().addFrameListener(this);
        if (riding_) UpdateRide();
        else UpdateCamera();
        return true;
    }

    void SnowboardModule::Stop(){
        if (!running_) return;
        running_ = false;
        AudioManager::getSingleton().ScriptStopSounds();
        loop_sound_ = 0;
        Ogre::Root::getSingleton().removeFrameListener(this);
        Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        camera->setPosition(camera_position_);
        camera->setOrientation(camera_orientation_);
        camera->setFOVy(camera_fov_);
        camera->setFarClipDistance(far_clip_);
        camera->setNearClipDistance(near_clip_);
        // The camera of the field, with its scroll.
        CameraManager::getSingleton().EndMovieCamera();
        sky_.Destroy();
        DestroyScene();
    }

    void SnowboardModule::DestroyScene(){
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        for (Ogre::MovableObject* object : objects_) scene->destroyMovableObject(object);
        objects_.clear();
        rider_nodes_.clear();
        object_nodes_.clear();
        object_frames_.clear();
        if (root_ != nullptr){
            root_->removeAndDestroyAllChildren();
            scene->destroySceneNode(root_);
            root_ = nullptr;
        }
    }

    bool SnowboardModule::IsFinished() const{return !running_ || finished_;}

    void SnowboardModule::CreateSlope(const int track){
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        const SnowboardCourse::Track& data = course_.GetTracks()[track];
        for (size_t first = 0; first < data.placements.size(); first += PIECE_BLOCKS){
            const size_t last = std::min(first + PIECE_BLOCKS, data.placements.size());
            Ogre::ManualObject* piece = scene->createManualObject(
              "SnowboardSlope" + std::to_string(track) + "_" + std::to_string(first)
            );
            objects_.push_back(piece);
            piece->begin(COLOUR_MATERIAL, Ogre::RenderOperation::OT_TRIANGLE_LIST, RESOURCE_GROUP);
            uint32_t base = 0;
            for (size_t p = first; p < last; ++ p){
                const int placement = static_cast<int>(p);
                for (int point = 0; point < SnowboardCourse::POINTS; ++ point){
                    piece->position(course_.GetPoint(track, placement, point));
                    piece->colour(course_.GetColour(track, placement, point));
                }
                const std::vector<int>& triangles = course_.GetBlocks()[data.placements[p].block].triangles;
                // Turned around, as the models, for the flipped z.
                for (size_t t = 0; t + 2 < triangles.size(); t += 3)
                    piece->triangle(base + triangles[t + 2], base + triangles[t + 1], base + triangles[t]);
                base += SnowboardCourse::POINTS;
            }
            piece->end();
            root_->createChildSceneNode()->attachObject(piece);
        }
    }

    void SnowboardModule::CreateScenery(const int track){
        const SnowboardCourse::Track& data = course_.GetTracks()[track];
        for (int placement = 0; placement < static_cast<int>(data.placements.size()); ++ placement){
            const std::array<int, 4>& scenery = data.placements[placement].scenery;
            const Ogre::Quaternion turn = course_.GetOrientation(track, placement);
            if (std::all_of(scenery.begin(), scenery.end(), [](const int model){return model == 0;})){
                for (const int point : pole_points_){
                    if (point < 0 || point >= SnowboardCourse::POINTS) continue;
                    CreateModel(pole_, course_.GetPoint(track, placement, point), turn);
                }
                continue;
            }
            // The first model that is 0 ends the list.
            for (const int model : scenery){
                if (model == 0) break;
                CreateModel(model, course_.GetPosition(track, placement), turn);
            }
        }
    }

    Ogre::Entity* SnowboardModule::CreateEntity(const int model){
        std::ostringstream mesh;
        mesh << "snowboard_" << models_ << "_" << std::setw(3) << std::setfill('0') << model << ".mesh";
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        Ogre::Entity* entity = scene->createEntity(
          "SnowboardModel" + std::to_string(models_created_ ++), mesh.str(), RESOURCE_GROUP
        );
        objects_.push_back(entity);
        return entity;
    }

    Ogre::Entity* SnowboardModule::CreateModel(
      const int model, const Ogre::Vector3& position, const Ogre::Quaternion& turn
    ){
        Ogre::Entity* entity = CreateEntity(model);
        Ogre::SceneNode* node = root_->createChildSceneNode(position, turn);
        node->attachObject(entity);
        return entity;
    }

    Ogre::Vector3 SnowboardModule::Middle(const int track, const float rows) const{
        int current = track;
        float along = std::max(0.0f, rows);
        // Past the end of a track, the camera looks into the first track of the fork.
        for (;;){
            const SnowboardCourse::Track& data = course_.GetTracks()[current];
            const float length = static_cast<float>(data.placements.size() * BLOCK_ROWS);
            if (along < length) break;
            const SnowboardCourse::Block& last = course_.GetBlocks()[data.placements.back().block];
            if (last.header[0] != FORK){
                along = length - 0.001f;
                break;
            }
            along -= length;
            current = data.next[0];
        }
        const int placement = static_cast<int>(along / BLOCK_ROWS);
        const float in_block = along - placement * BLOCK_ROWS;
        const int row = static_cast<int>(in_block);
        const float fraction = in_block - row;
        const Ogre::Vector3 near = course_.GetPoint(current, placement, row * SnowboardCourse::SIDE + MIDDLE_COLUMN);
        const Ogre::Vector3 far = course_.GetPoint(
          current, placement, (row + 1) * SnowboardCourse::SIDE + MIDDLE_COLUMN
        );
        return near + (far - near) * fraction;
    }

    void SnowboardModule::UpdateCamera(){
        Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        const Ogre::Vector3 eye = Middle(track_, rows_) + Ogre::Vector3(0, CAMERA_HEIGHT, 0);
        camera->setPosition(eye);
        const Ogre::Vector3 direction = (Middle(track_, rows_ + CAMERA_LOOK_AHEAD) - eye).normalisedCopy();
        const Ogre::Vector3 right = direction.crossProduct(Ogre::Vector3::UNIT_Y).normalisedCopy();
        camera->setOrientation(Ogre::Quaternion(right, right.crossProduct(direction), -direction));
        sky_.Update(direction);
    }

    void SnowboardModule::SetObjects(
      const SnowboardCourseObjects::Rules& rules, const std::vector<int>& track_starts,
      const std::vector<SnowboardCourseObjects::Object>& objects, const SnowboardCourseObjects::Balloons& balloons,
      const std::map<int, int>& gates, const std::vector<SnowboardCourseObjects::Motion>& motions
    ){
        course_objects_.Clear();
        course_objects_.SetGates(gates);
        course_objects_.SetMotions(motions);
        course_objects_.SetRules(rules);
        course_objects_.SetTrackStarts(track_starts);
        course_objects_.SetBalloons(balloons);
        for (const SnowboardCourseObjects::Object& object : objects) course_objects_.Add(object);
        course_objects_.MakePieces();
    }

    void SnowboardModule::CreateObjects(){
        // ff7.exe has y down: x stays, y and z turn around.
        const Ogre::Matrix3 flip(1, 0, 0, 0, -1, 0, 0, 0, -1);
        const SnowboardCourseObjects::Balloons& balloons = course_objects_.GetBalloons();
        object_nodes_.clear();
        object_frames_.clear();
        object_models_.clear();
        const std::vector<SnowboardCourseObjects::Object>& objects = course_objects_.GetObjects();
        for (size_t i = 0; i < objects.size(); ++ i){
            const SnowboardCourseObjects::Object& object = objects[i];
            object_frames_.emplace_back();
            object_models_.emplace_back();
            if (!object.drawn || object.models[0] == 0){
                object_nodes_.push_back(nullptr);
                continue;
            }
            // A point p of the models is at p * rotation + position: the matrix that turns columns is the
            // transpose. The rotation may be scaled.
            const Ogre::Matrix3 turn = flip * object.rotation.Transpose() * flip;
            Ogre::Vector3 scale;
            Ogre::Matrix3 rotation;
            Ogre::Vector3 shear;
            turn.QDUDecomposition(rotation, scale, shear);
            Ogre::SceneNode* node = root_->createChildSceneNode(
              SnowboardCourse::ToEngine(object.position), Ogre::Quaternion(rotation)
            );
            node->setScale(scale);
            if (course_objects_.IsBalloon(i)){
                // A model for each frame, with its texture, coloured by the tint of the balloon.
                for (int frame = 0; frame <= balloons.frame_mask; ++ frame){
                    Ogre::Entity* entity = CreateEntity(balloons.first_model + frame);
                    const std::string first = balloons.textures.empty() ? std::string() : balloons.textures[0];
                    for (unsigned int sub = 0; sub < entity->getNumSubEntities(); ++ sub){
                        Ogre::SubEntity* part = entity->getSubEntity(sub);
                        std::string material = part->getMaterialName();
                        if (!first.empty() && material == first)
                            material = balloons.textures[frame % balloons.textures.size()];
                        if (object.tint >= 0 && object.tint < static_cast<int>(balloons.tints.size()))
                            material = TintedMaterial(material, balloons.tints[object.tint]);
                        part->setMaterialName(material, RESOURCE_GROUP);
                    }
                    node->attachObject(entity);
                    object_frames_.back().push_back(entity);
                }
            }
            else{
                for (const int model : course_objects_.GetAllModels(i)){
                    Ogre::Entity* entity = CreateEntity(model);
                    node->attachObject(entity);
                    object_models_.back().emplace_back(model, entity);
                }
            }
            object_nodes_.push_back(node);
        }
        UpdateObjects();
    }

    std::string SnowboardModule::TintedMaterial(const std::string& material, const uint32_t tint){
        std::ostringstream name;
        name << material << "/" << std::hex << tint;
        Ogre::MaterialManager& manager = Ogre::MaterialManager::getSingleton();
        if (manager.resourceExists(name.str(), RESOURCE_GROUP)) return name.str();
        const Ogre::MaterialPtr original = manager.getByName(material, RESOURCE_GROUP);
        if (!original) return material;
        const Ogre::MaterialPtr tinted = original->clone(name.str());
        // 0x728d79 gives the vertices the colour of the tint, alpha included, which multiplies the texture.
        const Ogre::ColourValue colour(
          ((tint >> 16) & 0xff) / 255.0f, ((tint >> 8) & 0xff) / 255.0f, (tint & 0xff) / 255.0f, (tint >> 24) / 255.0f
        );
        Ogre::Pass* pass = tinted->getTechnique(0)->getPass(0);
        pass->setSceneBlending(Ogre::SBT_TRANSPARENT_ALPHA);
        pass->setDepthWriteEnabled(false);
        for (unsigned short u = 0; u < pass->getNumTextureUnitStates(); ++ u){
            Ogre::TextureUnitState* unit = pass->getTextureUnitState(u);
            unit->setColourOperationEx(
              Ogre::LBX_MODULATE, Ogre::LBS_TEXTURE, Ogre::LBS_MANUAL, Ogre::ColourValue::White, colour
            );
            unit->setAlphaOperation(Ogre::LBX_MODULATE, Ogre::LBS_TEXTURE, Ogre::LBS_MANUAL, 1, colour.a);
        }
        return name.str();
    }

    void SnowboardModule::UpdateObjects(){
        // ff7.exe has y down: x stays, y and z turn around.
        const Ogre::Matrix3 flip(1, 0, 0, 0, -1, 0, 0, 0, -1);
        const std::vector<SnowboardCourseObjects::Object>& objects = course_objects_.GetObjects();
        for (size_t i = 0; i < object_nodes_.size(); ++ i){
            Ogre::SceneNode* node = object_nodes_[i];
            if (node == nullptr) continue;
            const bool there = course_objects_.IsThere(i);
            node->setVisible(there && course_objects_.IsVisible(i));
            if (!there) continue;
            if (course_objects_.HasMoved(i)){
                // The same turn as when it was made, by rows, with the angles it has now.
                const Ogre::Matrix3 turn = flip * course_objects_.GetRotation(i).Transpose() * flip;
                Ogre::Vector3 scale;
                Ogre::Matrix3 rotation;
                Ogre::Vector3 shear;
                turn.QDUDecomposition(rotation, scale, shear);
                node->setOrientation(Ogre::Quaternion(rotation));
                node->setScale(scale);
                node->setPosition(SnowboardCourse::ToEngine(course_objects_.GetPosition(i)));
            }
            if (object_models_[i].size() > 1){
                const std::array<int, 2> models = course_objects_.GetModels(i);
                for (auto& entry : object_models_[i])
                    entry.second->setVisible(entry.first == models[0] || entry.first == models[1]);
            }
            if (object_frames_[i].empty()) continue;
            const int frame = course_objects_.GetFrame(i);
            for (size_t f = 0; f < object_frames_[i].size(); ++ f)
                object_frames_[i][f]->setVisible(static_cast<int>(f) == frame);
            node->setPosition(SnowboardCourse::ToEngine(
              objects[i].position + Ogre::Vector3(0, course_objects_.GetRise(i), 0)
            ));
        }
    }

    int SnowboardModule::LastMadeBlock() const{
        // ff7.exe makes the objects of the blocks it draws: the one of the rider and the ones ahead of it.
        const int current = course_objects_.GlobalBlock(ride_.GetTrack(), ride_.GetBlock());
        const SnowboardCourse::Track& track = course_.GetTracks()[ride_.GetTrack()];
        const size_t block = static_cast<size_t>(ride_.GetBlock());
        return block < track.ahead.size() ? current + track.ahead[block] + 1 : current;
    }

    void SnowboardModule::CreateRider(){
        for (const int object : rider_objects_){
            Ogre::Entity* entity = CreateModel(object, Ogre::Vector3::ZERO, Ogre::Quaternion::IDENTITY);
            rider_nodes_.push_back(entity->getParentSceneNode());
        }
    }

    uint16_t SnowboardModule::ReadButtons(){
        const InputManager& input = InputManager::getSingleton();
        const std::pair<const char*, uint16_t> buttons[] = {
            {"L2", SnowboardRide::L2}, {"R2", SnowboardRide::R2}, {"L1", SnowboardRide::L1}, {"R1", SnowboardRide::R1},
            {"MENU", SnowboardRide::TRIANGLE}, {"CONFIRM", SnowboardRide::CIRCLE}, {"CANCEL", SnowboardRide::CROSS},
            {"EXTRA", SnowboardRide::SQUARE}, {"walk_up", SnowboardRide::UP}, {"walk_right", SnowboardRide::RIGHT},
            {"walk_down", SnowboardRide::DOWN}, {"walk_left", SnowboardRide::LEFT}
        };
        uint16_t held = 0;
        for (const auto& button : buttons) if (input.IsGameEventPressed(button.first)) held |= button.second;
        return held;
    }

    void SnowboardModule::UpdateRide(){
        // ff7.exe has y down: x stays, y and z turn around.
        const Ogre::Matrix3 flip(1, 0, 0, 0, -1, 0, 0, 0, -1);
        const std::vector<SnowboardRide::Placement> parts = ride_.GetParts();
        for (size_t part = 0; part < parts.size() && part < rider_nodes_.size(); ++ part){
            // A point p of the part goes to p * rotation + position, so the matrix that turns columns is the
            // transpose.
            const Ogre::Matrix3 turn = flip * parts[part].rotation.Transpose() * flip;
            rider_nodes_[part]->setOrientation(Ogre::Quaternion(turn));
            rider_nodes_[part]->setPosition(SnowboardCourse::ToEngine(parts[part].position));
        }
        // view = turn * (p - target) + offset: the rows of the turn are the axes of the view (x right, y down,
        // z ahead).
        const Ogre::Matrix3 view = ride_.GetCameraTurn();
        const Ogre::Vector3 right = SnowboardCourse::ToEngine(Ogre::Vector3(view[0]));
        const Ogre::Vector3 up = - SnowboardCourse::ToEngine(Ogre::Vector3(view[1]));
        const Ogre::Vector3 ahead = SnowboardCourse::ToEngine(Ogre::Vector3(view[2]));
        Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        camera->setPosition(SnowboardCourse::ToEngine(ride_.GetCameraPosition()));
        camera->setOrientation(Ogre::Quaternion(right, up, - ahead));
        // The camera is the one of the field, that the race was started from: its field of view and the part of the
        // picture that the scroll of the field shows are not the ones of the race, and the field can change them
        // while the race goes on (the shake, a scroll that was not over).
        camera->resetFrustumExtents();
        if (ride_.GetCameraFov() > 0) camera->setFOVy(Ogre::Radian(Ogre::Degree(ride_.GetCameraFov())));
        sky_.Update(ahead);
        // The end of the story: the picture goes white, and then from white to black.
        const float fade = ride_.GetEndFade() / 255.0f;
        sky_.SetFade(
          ride_.IsEndFadeGrey() ? Ogre::ColourValue(fade, fade, fade, 1.0f) : Ogre::ColourValue(1.0f, 1.0f, 1.0f, fade)
        );
    }

    void SnowboardModule::UpdateSounds(){
        AudioManager& audio = AudioManager::getSingleton();
        const SnowboardRide::Constants& constants = ride_constants_;
        const int centre = 64;
        // 0x722935: a bounce makes its sound on a channel, at the full volume of the channel.
        const int bounce_channel = static_cast<int>(constants.sound_bounce_channel);
        for (const int sound : ride_.TakeSounds()){
            audio.ScriptSetChannelVolume(bounce_channel, 127, 0);
            audio.ScriptPlayChannelSound(std::to_string(sound - 1).c_str(), bounce_channel, centre);
        }
        // 0x722a64: the loop of the surface on the channel of its command (0x28 is the first), with the volume of the
        // speed. When the sound goes away the channel fades out at once.
        const int loop_channel = static_cast<int>(constants.sound_loop_command) - 0x27;
        const int sound = ride_.GetLoopSound();
        if (sound != loop_sound_){
            loop_sound_ = sound;
            loop_volume_ = -1;
            if (sound == 0) audio.ScriptSetChannelVolume(loop_channel, 0, 0);
            else audio.ScriptPlayChannelSound(std::to_string(sound - 1).c_str(), loop_channel, centre);
        }
        if (sound != 0){
            const int volume = ride_.GetLoopVolume();
            if (volume != loop_volume_){
                loop_volume_ = volume;
                audio.ScriptSetChannelVolume(loop_channel, volume, 0);
            }
        }
    }

    bool SnowboardModule::frameStarted(const Ogre::FrameEvent& event){
        if (!running_ || finished_) return true;
        if (riding_){
            if (!EntityManager::getSingleton().IsPaused() && !paused_){
                // A long frame (loading) does not skip the ride forward.
                time_ += ::Timer::getSingleton().GetGameFrameTime(event.timeSinceLastFrame);
                const float step = 1.0f / SnowboardRide::FRAME_RATE;
                const uint16_t buttons = ReadButtons();
                // The time of the race is real time, as ff7.exe takes it (0x723280).
                if (timing_)
                    race_time_ = std::min(
                      race_time_ + event.timeSinceLastFrame * ::Timer::getSingleton().GetGameTimeScale() * 1000.0,
                      double(MAX_RACE_TIME)
                    );
                while (time_ >= step && !ride_.IsFinished()){
                    time_ -= step;
                    ride_.Step(buttons);
                    course_objects_.Step(ride_, LastMadeBlock());
                    // The numbers of the sounds of ff7.exe count from 1: the file is one less.
                    for (const int sound : course_objects_.TakeSounds())
                        AudioManager::getSingleton().ScriptPlaySound(std::to_string(sound - 1).c_str());
                    UpdateSounds();
                    ++ frame_;
                    // In the story, the time starts when the rider leaves the start (0x719c95), and it stops at the
                    // goal (0x71a426).
                    if (models_ == "ev" && ride_.GetState() != static_cast<int>(ride_constants_.start_state))
                        timing_ = true;
                    // In the Gold Saucer, a gate starts the time of its course when the time isn't running.
                    if (models_ != "ev" && !timing_ && !ride_.IsFinished()){
                        const int course = course_objects_.GetGate(
                          course_objects_.GlobalBlock(ride_.GetTrack(), ride_.GetBlock())
                        );
                        if (course != 0){
                            timed_course_ = course;
                            timing_ = true;
                        }
                    }
                }
                finished_ = ride_.IsFinished();
                // The time stops at the goal (0x71a590).
                if (finished_ || ride_.IsPastGoal()) timing_ = false;
                UpdateObjects();
            }
            UpdateRide();
            return true;
        }
        if (!EntityManager::getSingleton().IsPaused()){
            rows_ += ::Timer::getSingleton().GetGameFrameTime(event.timeSinceLastFrame) * CAMERA_ROWS_PER_SECOND;
            const SnowboardCourse::Track& data = course_.GetTracks()[track_];
            const float length = static_cast<float>(data.placements.size() * BLOCK_ROWS);
            if (rows_ >= length){
                const SnowboardCourse::Block& last = course_.GetBlocks()[data.placements.back().block];
                if (last.header[0] == FORK){
                    rows_ -= length;
                    track_ = data.next[0];
                }
                else{
                    rows_ = length - 0.001f;
                    finished_ = true;
                }
            }
        }
        UpdateCamera();
        return true;
    }
}
