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
#include <cfloat>
#include <cmath>
#include <cstdlib>
#include <random>
#include <OgreEntity.h>
#include <OgreRoot.h>
#include <OgreSceneManager.h>
#include "common/Logger.h"
#include "engine/audio/AudioManager.h"
#include "engine/entity/EntityManager.h"
#include "engine/Timer.h"
#include "engine/graphics/CameraManager.h"
#include "engine/graphics/DebugDraw.h"
#include "engine/input/InputManager.h"
#include "modules/minigame/HighwayModule.h"

template<> VGears::HighwayModule* Ogre::Singleton<VGears::HighwayModule>::msSingleton = nullptr;

namespace VGears{

    namespace{

        const char* const RESOURCE_GROUP = "MINIGAME_MODELS";
        const char* const MESH_PREFIX = "highway_";
        /** Animation of the bike of Cloud riding, by its place. */
        const size_t BIKE_RIDING = 1;
        /**
         * The models face the other way than the road goes.
         *
         * It is made when it is first needed: Ogre::Degree depends on constants of Ogre that are initialised at
         * the start of the program, and with Ogre linked statically (Android) a quaternion made then was the
         * identity, and the vehicles faced backwards.
         */
        const Ogre::Quaternion& Turned(){
            static const Ogre::Quaternion turned(Ogre::Radian(3.14159265358979f), Ogre::Vector3::UNIT_Y);
            return turned;
        }
        /** Position along the road, from the riders, that is at the origin of the scene. */
        const float SCENE_MIDDLE = 2000.0f;
        /** How far the camera sees during the chase, past the sky of the background. */
        const float FAR_CLIP = 2500.0f;

        /** The near one of the fields is so close that the road would hide the bikes far from the camera. */
        const float NEAR_CLIP = 1.0f;

        /** The name of the first key bound to a game event. */
        std::string FirstKey(const char* event){
            const std::string keys = InputManager::getSingleton().ScriptGetGameEventKeys(event);
            return keys.substr(0, keys.find(','));
        }
    }

    HighwayModule::~HighwayModule(){
        // The scene may be gone already, so nothing of it is touched.
        if (running_) Ogre::Root::getSingleton().removeFrameListener(this);
    }

    void HighwayModule::Clear(){
        rules_ = HighwayGame::Rules();
        models_.clear();
        names_.fill("");
        stretches_.clear();
        surfaces_.clear();
        scenery_.Clear();
        paths_.clear();
        camera_events_.clear();
        fov_ = 0;
        ending_ = 0;
        steer_ = 0;
    }

    void HighwayModule::AddStretch(
      const int turn, const int radius, const int length, const int bank, const int pitch,
      const int width, const int surface
    ){
        HighwayRoad::Stretch stretch;
        stretch.turn = turn;
        stretch.radius = radius;
        stretch.length = length;
        stretch.bank = bank;
        stretch.pitch = pitch;
        stretch.width = width;
        stretch.surface = surface;
        stretches_.push_back(stretch);
    }

    void HighwayModule::AddSurfaceTile(const int texture){
        if (!surfaces_.empty()) surfaces_.back().push_back(texture);
    }

    void HighwayModule::AddAnimation(const std::string& name){
        if (!models_.empty()) models_.back().animations.push_back(name);
    }

    void HighwayModule::SetName(const int character, const std::string& name){
        if (character >= 0 && character < HighwayGame::CHARACTER_COUNT) names_[character] = name;
    }

    bool HighwayModule::Start(
      const int duration, const int enemies_leave, const int motor_ball, const int road_width,
      const bool arcade
    ){
        Stop();
        if (!rules_.IsComplete() || models_.size() < MODEL_COUNT || stretches_.empty()) return false;
        scenery_.GetRoad().Clear();
        for (const HighwayRoad::Stretch& stretch : stretches_) scenery_.GetRoad().AddStretch(stretch);
        for (const std::vector<int>& surface : surfaces_) scenery_.GetRoad().AddSurface(surface);
        scenery_.SetHasRoad();
        if (!scenery_.IsComplete()) return false;
        if (!Ogre::ResourceGroupManager::getSingleton().resourceExists(
          RESOURCE_GROUP, MESH_PREFIX + models_[CLOUD].name + ".mesh"
        ))
            return false;
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        root_ = scene->getRootSceneNode()->createChildSceneNode("Highway");
        running_ = true;
        try{
            truck_ = CreateModel("HighwayTruck", arcade ? TRUCK_ARCADE : TRUCK_STORY, 0);
            bike_ = CreateModel("HighwayBike", BIKE, BIKE_RIDING);
            cloud_ = CreateModel("HighwayCloud", CLOUD, IDLE);
            ball_ = CreateModel("HighwayBall", MOTOR_BALL, 0);
            for (Model* model : {&truck_, &bike_, &cloud_, &ball_}) model->node->setOrientation(Turned());
            ball_.node->setVisible(false);
        }
        catch (const Ogre::Exception& exception){
            LOG_ERROR("Could not create the motorbike chase: " + exception.getDescription());
            running_ = false;
            DestroyModel(truck_);
            DestroyModel(bike_);
            DestroyModel(cloud_);
            DestroyModel(ball_);
            return false;
        }
        arcade_ = arcade;
        time_ = 0;
        HighwayGame::Course course;
        course.duration = duration;
        course.enemies_leave = enemies_leave;
        course.motor_ball = motor_ball;
        course.road_width = road_width;
        course.ending = ending_;
        course.steer = steer_;
        course.arcade = arcade;
        course.paths = paths_;
        game_.Start(rules_, course, std::random_device()());
        camera_.Start(rules_, paths_);
        next_camera_event_ = 0;
        HighwayScenery::Settings settings;
        settings.segment_length = rules_.segment_length;
        settings.road_edge = rules_.road_edge;
        settings.barrier_height = rules_.barrier_height;
        settings.rider_ahead = rules_.rider_ahead;
        settings.road_drawn = rules_.road_drawn;
        settings.road_end_tile = rules_.road_end_tile;
        try{
            // The road goes on while it stops in the ending.
            const int units = duration + (ending_ > 0 ? HighwayGame::EndingLength(rules_, arcade) : 0);
            scenery_.Create(root_, RESOURCE_GROUP, settings, units, SCENE_MIDDLE);
        }
        catch (const Ogre::Exception& exception){
            // The chase can be played without it.
            LOG_ERROR("Could not create the road of the motorbike chase: " + exception.getDescription());
        }

        Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        camera_position_ = camera->getPosition();
        camera_orientation_ = camera->getOrientation();
        camera_fov_ = camera->getFOVy();
        camera->resetFrustumExtents();
        if (fov_ > 0) camera->setFOVy(Ogre::Radian(Ogre::Degree(fov_)));
        far_clip_ = camera->getFarClipDistance();
        camera->setFarClipDistance(FAR_CLIP);
        near_clip_ = camera->getNearClipDistance();
        camera->setNearClipDistance(NEAR_CLIP);

        Ogre::Root::getSingleton().addFrameListener(this);
        UpdateScene(0);
        StartSounds();
        return true;
    }

    void HighwayModule::Stop(){
        if (!running_) return;
        running_ = false;
        if (sounds_started_){
            AudioManager& audio = AudioManager::getSingleton();
            audio.ScriptStopSounds();
            audio.ScriptSetChannelVolume(0, 127, 0);
            sounds_started_ = false;
        }
        Ogre::Root::getSingleton().removeFrameListener(this);
        Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        camera->setPosition(camera_position_);
        camera->setOrientation(camera_orientation_);
        camera->setFOVy(camera_fov_);
        camera->setFarClipDistance(far_clip_);
        camera->setNearClipDistance(near_clip_);

        for (auto& enemy : enemies_) DestroyModel(enemy.second);
        for (auto& rider : riders_) DestroyModel(rider.second);
        enemies_.clear();
        riders_.clear();
        DestroyModel(truck_);
        DestroyModel(bike_);
        DestroyModel(cloud_);
        DestroyModel(ball_);
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        scenery_.Destroy();
        root_->removeAndDestroyAllChildren();
        scene->destroySceneNode(root_);
        root_ = nullptr;
    }

    bool HighwayModule::IsFinished() const{return !running_ || game_.IsFinished();}

    bool HighwayModule::frameStarted(const Ogre::FrameEvent& event){
        if (!running_) return true;
        // Nothing moves while the game is paused.
        const bool paused = EntityManager::getSingleton().IsPaused();
        float delta_time = 0;
        if (!paused && !game_.IsFinished()){
            // A long frame (loading) does not skip the game forward.
            delta_time = ::Timer::getSingleton().GetGameFrameTime(event.timeSinceLastFrame);
            time_ += delta_time;
            const float step = 1.0f / HighwayGame::FRAME_RATE;
            const HighwayGame::Controls controls = ReadControls();
            while (time_ >= step){
                time_ -= step;
                game_.Step(controls);
                AfterStep();
            }
        }
        UpdateScene(delta_time);
        DrawKeys();
        return true;
    }

    void HighwayModule::AfterStep(){
        const HighwayGame::Events& events = game_.GetEvents();
        const HighwayGame::Rules& rules = game_.GetRules();
        camera_.Advance();
        while (next_camera_event_ < camera_events_.size()
          && camera_events_[next_camera_event_].first <= game_.GetDistance()
        ){
            const int event = camera_events_[next_camera_event_ ++].second;
            camera_.Do(static_cast<HighwayCamera::Event>(event), game_.GetRoadPosition());
        }
        if (events.ending_started){
            camera_.PlayPath(
              arcade_ ? rules.arcade_camera_path : rules.story_camera_path,
              arcade_ ? rules.arcade_camera_speed : rules.story_camera_speed
            );
        }
        // Now and then an enemy being defeated is shown from closer, from one side or the other.
        if (events.enemy_defeated_among_others && camera_.GetMode() == HighwayCamera::CHASE)
            camera_.PlayPath(rules.hit_path + std::rand() % 2, rules.hit_speed);

        // The sounds of ff7.exe: on the third channel the engines of the others (0x650df1, a loop that the
        // Motor Ball takes over), on the fourth the one of the bike of Cloud, and the effects on the first.
        AudioManager& audio = AudioManager::getSingleton();
        const int centre = 64;
        if (events.ball_appeared){
            audio.ScriptStopChannel(3);
            audio.ScriptPlayChannelSound(SoundFile(rules.sound_motor_ball).c_str(), 3, centre);
        }
        // The locks count down every frame (0x650c24).
        for (int& lock : channel_lock_) if (lock > 0) -- lock;
        if (pop_wait_ > 0) -- pop_wait_;
        // The sword whooshes in the part of the swing that hits, and sounds again if it reaches something.
        if (events.swing_window){
            audio.ScriptSetChannelVolume(2, cloud_volume_, 0);
            PlayEffect(rules.sound_swing, 2, rules.sound_swing_lock);
        }
        if (events.sword_hit){
            audio.ScriptSetChannelVolume(2, cloud_volume_, 0);
            PlayEffect(rules.sound_hit, 2, rules.sound_hit_lock);
        }
        if (events.enemy_defeated) PlayEffect(rules.sound_defeat, 1, rules.sound_defeat_lock);
        if (events.collided){
            audio.ScriptSetChannelVolume(2, rules.sound_collision_volume, 0);
            PlayEffect(rules.sound_collision, 2, rules.sound_collision_lock);
        }
        // Now and then the engine of Cloud pops, if he is not swinging (0x654a25 to 0x654a71).
        if (!game_.IsEnding() && game_.GetSwingSide() == 0 && pop_wait_ == 0
          && std::rand() % std::max(1, rules.sound_pop_chance) == 0
        ){
            PlayEffect(rules.sound_pop, 2, 0);
            pop_wait_ = rules.sound_pop_wait;
        }
        if (events.braked){
            // The engines stop and the brakes squeal on both channels (0x65102f).
            for (const int channel : {3, 4}){
                audio.ScriptSetChannelVolume(channel, 127, 0);
                audio.ScriptStopChannel(channel);
                audio.ScriptPlayChannelSound(SoundFile(rules.sound_brake).c_str(), channel, centre);
            }
        }
        if (events.silenced){
            for (const int channel : {3, 4}){
                audio.ScriptStopChannel(channel);
                audio.ScriptSetChannelVolume(channel, 0, 0);
            }
        }
        if (events.faded) audio.ScriptSetChannelVolume(0, 0, rules.sound_fade_time / 60.0f);
    }

    std::string HighwayModule::SoundFile(const int sound){return std::to_string(sound - 1);}

    void HighwayModule::PlayEffect(const int sound, const int channel, const int lock){
        int* counter = channel == 1 ? &channel_lock_[0] : (channel == 2 ? &channel_lock_[1] : nullptr);
        if (counter != nullptr && *counter > 0 && lock >= 0) return;
        AudioManager::getSingleton().ScriptPlayChannelSound(SoundFile(sound).c_str(), channel, 64);
        if (counter != nullptr) *counter = std::abs(lock);
    }

    void HighwayModule::StartSounds(){
        AudioManager& audio = AudioManager::getSingleton();
        for (int channel = 1; channel <= 4; ++ channel) audio.ScriptSetChannelVolume(channel, 127, 0);
        audio.ScriptPlayChannelSound(SoundFile(rules_.sound_bike_loop).c_str(), 4, 64);
        audio.ScriptPlayChannelSound(SoundFile(rules_.sound_enemy_loop).c_str(), 3, 64);
        channel_lock_ = {0, 0};
        pop_wait_ = 0;
        cloud_volume_ = 127;
        sounds_started_ = true;
    }

    void HighwayModule::UpdateSounds(){
        if (!sounds_started_) return;
        AudioManager& audio = AudioManager::getSingleton();
        const Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        const Ogre::Vector3 eye = camera->getPosition();
        const Ogre::Vector3 right = camera->getRealRight();
        const Ogre::Vector3 forward = camera->getRealDirection();
        // How loud (the farther, the lower, down to the farthest that counts) and on which side (a
        // sixteenth of the circle to a side is all the way to it) something that is seen is heard.
        auto hear = [&](const Ogre::Vector3& position, int& volume, int& pan){
            const Ogre::Vector3 offset = position - eye;
            const int distance = static_cast<int>(offset.length() / HighwayScenery::SCALE);
            volume = 127 - std::min(distance >> 5, rules_.sound_distance_max);
            const float side = std::atan2(offset.dotProduct(right), offset.dotProduct(forward));
            pan = std::max(0, std::min(127, 64 + static_cast<int>(Ogre::Radian(side).valueDegrees() * 64.0f / 22.5f)));
            return distance;
        };
        int volume = 0;
        int pan = 64;
        hear(cloud_.node->getPosition(), volume, pan);
        audio.ScriptSetChannelPan(4, pan, 0);
        audio.ScriptSetChannelVolume(4, volume, 0);
        audio.ScriptSetChannelVolume(1, volume, 0);
        audio.ScriptSetChannelPan(2, pan, 0);
        cloud_volume_ = volume;
        // The third channel follows the nearest of the enemies and the Motor Ball, and is silent with none.
        int nearest = -1;
        int nearest_volume = 0;
        int nearest_pan = 64;
        auto consider = [&](const Ogre::Vector3& position){
            int other_volume = 0;
            int other_pan = 64;
            const int distance = hear(position, other_volume, other_pan);
            if (nearest >= 0 && distance >= nearest) return;
            nearest = distance;
            nearest_volume = other_volume;
            nearest_pan = other_pan;
        };
        for (const auto& enemy : enemies_) consider(enemy.second.node->getPosition());
        if (game_.GetMotorBall() != nullptr) consider(ball_.node->getPosition());
        if (nearest >= 0){
            audio.ScriptSetChannelPan(3, nearest_pan, 0);
            audio.ScriptSetChannelVolume(3, nearest_volume, 0);
        }
        else audio.ScriptSetChannelVolume(3, 0, 0);
    }

    HighwayGame::Controls HighwayModule::ReadControls() const{
        const InputManager& input = InputManager::getSingleton();
        HighwayGame::Controls controls;
        controls.left = input.IsGameEventPressed("walk_left");
        controls.right = input.IsGameEventPressed("walk_right");
        controls.forward = input.IsGameEventPressed("walk_up");
        controls.back = input.IsGameEventPressed("walk_down");
        controls.slash_left
          = input.IsGameEventPressed("MENU") || input.IsGameEventPressed("EXTRA");
        controls.slash_right = input.IsGameEventPressed("CONFIRM");
        return controls;
    }

    HighwayModule::Model HighwayModule::CreateModel(
      const std::string& name, const int data, const size_t animation
    ){
        Model model;
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        const std::string mesh = MESH_PREFIX + models_[data].name + ".mesh";
        model.entity = scene->createEntity(name, mesh, RESOURCE_GROUP);
        model.node = root_->createChildSceneNode();
        model.node->setScale(Ogre::Vector3(HighwayScenery::SCALE * model_scale_));
        model.node->attachObject(model.entity);
        Animate(model, data, animation, true);
        return model;
    }

    void HighwayModule::DestroyModel(Model& model){
        if (model.entity == nullptr) return;
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        model.node->detachAllObjects();
        scene->destroyEntity(model.entity);
        scene->destroySceneNode(model.node);
        model = Model();
    }

    void HighwayModule::Animate(Model& model, const int data, const size_t animation, const bool loop){
        if (animation >= models_[data].animations.size()) return;
        const std::string& name = models_[data].animations[animation];
        Ogre::AnimationStateSet* states = model.entity->getAllAnimationStates();
        if (states == nullptr || !states->hasAnimationState(name)) return;
        Ogre::AnimationState* state = states->getAnimationState(name);
        if (state == model.animation) return;
        if (model.animation != nullptr) model.animation->setEnabled(false);
        model.animation = state;
        model.animation->setTimePosition(0);
        model.animation->setLoop(loop);
        model.animation->setEnabled(true);
    }

    void HighwayModule::UpdateScene(const float delta_time){
        // Between two steps of the rules the road goes on, so it moves smoothly.
        const float step = static_cast<float>(game_.GetSpeed()) * HighwayGame::FRAME_RATE;
        const float travelled = game_.GetRoadPosition() + (game_.IsFinished() ? 0 : time_ * step);
        scenery_.Update(travelled);
        Follow(truck_, game_.GetTruck(), Ogre::Quaternion::IDENTITY);
        Follow(bike_, game_.GetPlayer(), Ogre::Quaternion::IDENTITY);
        Follow(cloud_, game_.GetPlayer(), Ogre::Quaternion::IDENTITY);
        const HighwayGame::Body* ball = game_.GetMotorBall();
        ball_.node->setVisible(ball != nullptr);
        if (ball != nullptr) Follow(ball_, *ball, Ogre::Quaternion::IDENTITY);
        // One swing strikes the side Cloud holds the sword on, the left of the screen, and the other takes
        // it across to the right. His bike keeps riding: its other animations move it away, as in a fall.
        const int swing = game_.GetSwingSide();
        const int lean_frame = game_.GetLeanFrame();
        const int cloud_pose = game_.GetCloudPose();
        const int truck_pose = game_.GetTruckPose();
        const int truck = arcade_ ? TRUCK_ARCADE : TRUCK_STORY;
        if (truck_pose >= 0){
            Pose(
              truck_, truck, game_.GetRules().truck_pose_animation, truck_pose,
              game_.GetRules().truck_pose_length
            );
        }
        if (cloud_pose >= 0){
            Pose(
              cloud_, CLOUD, game_.GetRules().cloud_pose_animation, cloud_pose,
              game_.GetRules().cloud_pose_length
            );
        }
        else if (swing != 0) Animate(cloud_, CLOUD, swing < 0 ? SLASH_LEFT : SLASH_RIGHT, false);
        else if (lean_frame >= 0) Animate(cloud_, CLOUD, LEAN, false);
        else Animate(cloud_, CLOUD, IDLE, true);
        std::map<int, bool> alive;
        for (const HighwayGame::Enemy& enemy : game_.GetEnemies()){
            alive[enemy.id] = true;
            if (enemies_.count(enemy.id) == 0){
                const std::string id = std::to_string(enemy.id);
                enemies_[enemy.id] = CreateModel("HighwayEnemy" + id, ENEMY_BIKE + enemy.kind, 0);
                riders_[enemy.id] = CreateModel("HighwayRider" + id, RIDER, 0);
            }
            Model& bike = enemies_[enemy.id];
            Model& rider = riders_[enemy.id];
            // A fallen one rolls over.
            const int fallen = enemy.state == HighwayGame::DYING
              ? game_.GetRules().dying_frames - enemy.timer : 0;
            const Ogre::Quaternion lean(
              Ogre::Degree(std::min(fallen * 6.0f, 90.0f)), Ogre::Vector3::UNIT_Z
            );
            Follow(bike, enemy, lean);
            Follow(rider, enemy, lean);
        }
        for (auto it = enemies_.begin(); it != enemies_.end();){
            if (alive.count(it->first) != 0){
                ++ it;
                continue;
            }
            DestroyModel(it->second);
            DestroyModel(riders_[it->first]);
            riders_.erase(it->first);
            it = enemies_.erase(it);
        }

        if (truck_pose < 0 && truck_.animation != nullptr) truck_.animation->addTime(delta_time);
        for (Model* model : {&bike_, &ball_}){
            if (model->animation != nullptr) model->animation->addTime(delta_time);
        }
        // A swing and a lean follow the game, whatever the length of their animations.
        if (cloud_.animation != nullptr && cloud_pose < 0){
            if (cloud_.animation->getLoop()) cloud_.animation->addTime(delta_time);
            else{
                const float progress = swing != 0 ? game_.GetSwingProgress()
                  : static_cast<float>(lean_frame) / std::max(1, game_.GetRules().lean_last_frame);
                cloud_.animation->setTimePosition(progress * cloud_.animation->getLength());
            }
        }
        for (auto& enemy : enemies_)
            if (enemy.second.animation != nullptr) enemy.second.animation->addTime(delta_time);
        for (auto& rider : riders_)
            if (rider.second.animation != nullptr) rider.second.animation->addTime(delta_time);
        UpdateCamera(travelled);
        UpdateSounds();
    }

    void HighwayModule::Pose(
      Model& model, const int data, const int animation, const int frame, const int length
    ){
        Animate(model, data, static_cast<size_t>(animation), false);
        if (model.animation == nullptr || length <= 0) return;
        model.animation->setTimePosition(
          std::min(1.0f, static_cast<float>(frame) / length) * model.animation->getLength()
        );
    }

    void HighwayModule::Follow(Model& model, const HighwayGame::Body& body, const Ogre::Quaternion& lean){
        model.node->setPosition(scenery_.ToScene(body.x, body.z));
        model.node->setOrientation(scenery_.Orientation(body.z) * lean * Turned());
    }

    void HighwayModule::UpdateCamera(const float travelled){
        const float scale = HighwayScenery::SCALE;
        const Ogre::Vector3 up = scenery_.Up();
        auto place = [this, &up, scale](const HighwayCamera::Spot& spot){
            return scenery_.ToScene(spot.x, spot.z) + up * (spot.height * scale);
        };
        HighwayCamera::View view = camera_.GetView(travelled, game_.GetPlayer(), FLT_MAX);
        // What is closest to the camera, other than Cloud, makes it rise.
        const Ogre::Vector3 eye = place(view.eye);
        float nearest = eye.distance(truck_.node->getPosition());
        for (const auto& enemy : enemies_)
            nearest = std::min(nearest, eye.distance(enemy.second.node->getPosition()));
        if (game_.GetMotorBall() != nullptr)
            nearest = std::min(nearest, eye.distance(ball_.node->getPosition()));
        view = camera_.GetView(travelled, game_.GetPlayer(), nearest / scale);

        const Ogre::Vector3 lift = up * (view.lift * scale);
        const Ogre::Vector3 position = eye + lift * 1.5f;
        const Ogre::Vector3 direction = (place(view.target) - (eye + lift)).normalisedCopy();
        // It banks with the road.
        const Ogre::Vector3 banked = scenery_.Orientation(view.eye.z) * Ogre::Vector3::UNIT_Y;
        const Ogre::Vector3 right = direction.crossProduct(banked).normalisedCopy();
        Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        camera->setPosition(position);
        camera->setOrientation(Ogre::Quaternion(right, right.crossProduct(direction), -direction));
    }

    void HighwayModule::DrawKeys() const{
        // The portraits, the health bars and the scores are drawn by the scripts (ui/highway).
        const float width = DEBUG_DRAW.ScreenWidth();
        const float height = DEBUG_DRAW.ScreenHeight();
        DEBUG_DRAW.SetScreenSpace(true);
        DEBUG_DRAW.SetFadeEnabled(false);
        DEBUG_DRAW.SetTextAlignment(DEBUG_DRAW.LEFT);
        DEBUG_DRAW.SetColour(Ogre::ColourValue::White);
        // The keys are the ones the player has chosen. The debug font is 8 pixels wide per character.
        const std::string hint = "Ride: " + FirstKey("walk_up") + " " + FirstKey("walk_left") + " "
          + FirstKey("walk_down") + " " + FirstKey("walk_right")
          + "   Slash left: " + FirstKey("EXTRA") + " or " + FirstKey("MENU")
          + "   Slash right: " + FirstKey("CONFIRM");
        DEBUG_DRAW.Text(width - static_cast<int>(hint.size()) * 8 - 20, height - 20, hint);
    }
}
