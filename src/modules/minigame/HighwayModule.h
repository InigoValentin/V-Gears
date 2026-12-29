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
#include "modules/minigame/HighwayCamera.h"
#include "modules/minigame/HighwayGame.h"
#include "modules/minigame/HighwayScenery.h"

namespace VGears{

    /**
     * Plays the motorbike chase on the screen.
     *
     * A script gives it the rules, models and names (set_rule, add_model, add_animation, set_name) and the road
     * with its scenery (add_stretch, add_surface, add_piece and the rest), starts it
     * with what the game data says of the chase and waits until it is finished, reads the
     * results and stops it. While it runs it reads the buttons, moves its own models and camera, and draws
     * the health and the score. The scripts hide the field behind it.
     */
    class HighwayModule : public Ogre::Singleton<HighwayModule>, public Ogre::FrameListener{

        public:

            HighwayModule() = default;
            ~HighwayModule() override;

            /** Forgets the rules, the models and the road. */
            void Clear();

            /** Sets a number of the rules, see HighwayGame::Rules. */
            bool SetRule(const std::string& name, const int value){return rules_.Set(name, value);}

            /** Adds a model, in the order of the table of ff7.exe. */
            void AddModel(const std::string& name){models_.push_back({name, {}});}

            /** Adds an animation to the last model added. */
            void AddAnimation(const std::string& name);

            /** The name of a character, for the health bars. */
            void SetName(const int character, const std::string& name);

            /** Adds a stretch of road, see HighwayRoad::Stretch. */
            void AddStretch(
              const int turn, const int radius, const int length, const int bank, const int pitch,
              const int width, const int surface
            );

            /** Starts a new surface of the road. */
            void AddSurface(){surfaces_.push_back({});}

            /** Adds a texture of asphalt to the last surface. */
            void AddSurfaceTile(const int texture);

            /** Adds a piece of scenery, see HighwayScenery::Piece. */
            void AddPiece(
              const int unit, const int stream, const int piece, const int x, const int height, const int flags,
              const int yaw
            ){
                scenery_.AddPiece({unit, stream, piece, x, height, flags, yaw});
            }

            /** Shows or hides a layer of the background after some units of road. */
            void AddSwitch(const int time, const int layer, const bool on){scenery_.AddSwitch(time, layer, on);}

            /** The name of the file of a piece of scenery. */
            void SetPieceName(const int number, const std::string& name){scenery_.SetPieceName(number, name);}

            void AddAsphalt(const std::string& name){scenery_.AddAsphalt(name);}
            void AddBarrier(const std::string& name){scenery_.AddBarrier(name);}

            /** The piece of a layer of the background: 0 skyline, 1 clouds, 2 pillars, 3 sky. */
            void SetBackground(const int layer, const int piece){scenery_.SetBackground(layer, piece);}

            /**
             * The scales of the models, the scenery and the background, and how far under the view this one is.
             */
            void SetScales(const float model, const float piece, const float background, const float drop){
                model_scale_ = model;
                scenery_.SetScales(piece, background, drop);
            }

            /** Starts a new recorded path. */
            void AddPath(){paths_.push_back({});}

            /** Adds a frame to the last path. */
            void AddPathFrame(const int x, const int y, const int z){
                if (!paths_.empty()) paths_.back().insert(paths_.back().end(), {x, y, z});
            }

            /** A change of the camera after some units of road, see HighwayCamera::Event. */
            void AddCameraEvent(const int time, const int event){camera_events_.push_back({time, event});}

            /** The field of view of the camera, up and down, in degrees. */
            void SetCameraFov(const float degrees){fov_ = degrees;}

            /** Units of road after which the ending starts and after which Cloud is taken to a side. */
            void SetEnding(const int ending, const int steer){
                ending_ = ending;
                steer_ = steer;
            }

            /**
             * Starts the chase.
             *
             * @param[in] duration Units of road it lasts.
             * @param[in] enemies_leave Units of road after which the enemies leave.
             * @param[in] motor_ball Units of road after which the Motor Ball shows up, 0 if it doesn't.
             * @param[in] road_width Width of the road.
             * @param[in] arcade True for the arcade version, which shows the score.
             * @return False if the rules, the models or the road are missing: then nothing is started.
             */
            bool Start(
              const int duration, const int enemies_leave, const int motor_ball, const int road_width,
              const bool arcade
            );

            /** Removes everything it made and gives the camera back. */
            void Stop();

            bool IsFinished() const;
            int GetScore() const{return game_.GetScore();}
            int GetHealth(const int character) const{return game_.GetHealth(character);}
            /** The frames of the chase gone by, at HighwayGame::FRAME_RATE. */
            int GetFrame() const{return game_.GetFrame();}

            bool frameStarted(const Ogre::FrameEvent& event) override;

        private:

            /** A model of the scene. */
            /** A model of the installed data: its name and those of its animations. */
            struct ModelData{
                std::string name;
                std::vector<std::string> animations;
            };

            /** The models by their place in the table of ff7.exe. */
            enum ModelIndex{
                CLOUD, BIKE, TRUCK_STORY, TRUCK_ARCADE, MOTOR_BALL, RIDER, ENEMY_BIKE, MODEL_COUNT = ENEMY_BIKE + 3
            };

            /** Animations of Cloud, by their place. */
            enum CloudAnimation{IDLE = 0, SLASH_LEFT = 2, SLASH_RIGHT = 3, LEAN = 4};

            struct Model{
                Ogre::SceneNode* node = nullptr;
                Ogre::Entity* entity = nullptr;
                Ogre::AnimationState* animation = nullptr;
            };

            Model CreateModel(const std::string& name, const int model, const size_t animation);
            void DestroyModel(Model& model);
            /** Changes the animation of a model, if it has it. They are named as their A files, and are given by their place in the model. */
            void Animate(Model& model, const int data, const size_t animation, const bool loop);
            void UpdateScene(const float delta_time);
            /** Puts a model on the road where a body of the rules is, leaning as given. */
            void Follow(Model& model, const HighwayGame::Body& body, const Ogre::Quaternion& lean);
            /** Moves the camera and plays the sounds after a step of the rules. */
            void AfterStep();
            /** Starts the loops of the engines, as the chase starts. */
            void StartSounds();
            /**
             * Sets how loud and on which side the loops are, from where the camera and what it sees are
             * (0x65a3ec to 0x65ab6e): the bike of Cloud and the nearest of the others.
             */
            void UpdateSounds();
            /**
             * Plays an effect on a channel as ff7.exe does (0x6516cc to 0x6518bd): the first two keep from playing
             * another one for as many frames as the lock says, unless it is negative, which plays it anyway.
             */
            void PlayEffect(const int sound, const int channel, const int lock);
            /** The file of a sound of the table of ff7.exe, whose numbers are counted from one. */
            static std::string SoundFile(const int sound);
            /** Sets a model at a frame of an animation of its own. */
            void Pose(Model& model, const int data, const int animation, const int frame, const int length);
            /** Points the camera. @param[in] travelled Game units of road gone by. */
            void UpdateCamera(const float travelled);
            /** Writes the keys that ride and slash. */
            void DrawKeys() const;
            HighwayGame::Controls ReadControls() const;

            HighwayGame game_;
            HighwayGame::Rules rules_;
            std::vector<ModelData> models_;
            std::array<std::string, HighwayGame::CHARACTER_COUNT> names_;
            bool running_ = false;
            bool sounds_started_ = false;
            /** Frames left until the first and the second channel play an effect again. */
            std::array<int, 2> channel_lock_ = {0, 0};
            /** Frames left until the engine of Cloud may pop again. */
            int pop_wait_ = 0;
            /** How loud the bike of Cloud is for the camera, which the effects of the sword have. */
            int cloud_volume_ = 127;
            bool arcade_ = false;
            float time_ = 0;
            HighwayScenery scenery_;
            HighwayCamera camera_;
            std::vector<std::vector<int>> paths_;
            /** The changes of the camera, as units of road and what to do, and the next one. */
            std::vector<std::pair<int, int>> camera_events_;
            size_t next_camera_event_ = 0;
            float fov_ = 0;
            int ending_ = 0;
            int steer_ = 0;
            /** The surfaces of the road being given, which it takes when the chase starts. */
            std::vector<std::vector<int>> surfaces_;
            std::vector<HighwayRoad::Stretch> stretches_;
            float far_clip_ = 0;
            float model_scale_ = 1;
            float near_clip_ = 0;
            Ogre::SceneNode* root_ = nullptr;
            Model truck_;
            Model bike_;
            Model cloud_;
            Model ball_;
            std::map<int, Model> enemies_;
            std::map<int, Model> riders_;
            Ogre::Vector3 camera_position_;
            Ogre::Quaternion camera_orientation_;
            Ogre::Radian camera_fov_;
    };
}
