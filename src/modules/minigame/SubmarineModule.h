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

#include <algorithm>
#include <array>
#include <string>
#include <tuple>
#include <vector>
#include <Ogre.h>
#include "modules/minigame/SubmarineCamera.h"
#include "modules/minigame/SubmarineEnemies.h"
#include "modules/minigame/SubmarineShake.h"
#include "modules/minigame/SubmarineMines.h"
#include "modules/minigame/SubmarineShip.h"
#include "modules/minigame/SubmarineTerrain.h"
#include "modules/minigame/SubmarineTorpedoes.h"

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

            /** The points of the stage that the enemies go through (see SubmarineEnemies). */
            void SetNodes(const std::vector<SubmarineEnemies::Node>& nodes){enemies_.SetNodes(nodes);}

            /** Adds an enemy at its start (the position in cells, the numbers as in the records of the stage). */
            void AddEnemy(const int model, const std::array<int, 3>& cell, const int pitch, const int yaw, const int speed,
              const int target_speed, const int node, const int health){
                enemies_.Add(model, cell, pitch, yaw, speed, target_speed, node, health);
            }

            /** Gives the player's ship what the installer read; without it, the scene is only shown. */
            bool SetShip(const SubmarineShip::Settings& settings){
                const auto number = [&settings](const char* name){
                    const auto found = settings.constants.find(name);
                    return found != settings.constants.end() ? found->second : 0;
                };
                enemies_.SetSonar(number("sonar_range"), number("sonar_window"), number("sonar_speed"));
                enemies_.SetLaunchers(number("launcher_recharge"), 512);
                if (number("cone_front") > 0 && number("cone_aim") > 0) enemies_.SetCones(number("cone_front"), number("cone_aim"));
                terrain_.SetUp({
                  number("terrain_top"), number("terrain_blue_base"), number("terrain_blue_step"), number("terrain_green_base"),
                  number("terrain_green_shift"), number("terrain_centre"), number("terrain_window_back"), number("terrain_window")
                });
                ship_ready_ = ship_.SetUp(settings);
                camera_ready_ = camera_.SetUp(settings.constants);
                shake_.SetUp(settings.constants);
                return ship_ready_;
            }

            /**
             * The end of the mission: the camera turns away in a swoop (0x775618), and a ship that is destroyed shakes
             * the screen (0x774b49).
             */
            void EndView(const bool destroyed){
                if (camera_ready_) camera_.End();
                if (destroyed) shake_.Destroyed();
                EndSounds();
            }

            /**
             * The volume of the alarm (0x788b61): what each warning light adds (the corner 0x788c1f, the first of the
             * middle 0x788d60 and the second 0x788e02), up to a limit. In the story the music follows it from the
             * second after the change of track (0x77491a), so the script asks for it.
             */
            int GetAlarmVolume() const;

            /** The model of the mines (it has to be one of the models that were added). */
            void SetMineModel(const int model){mine_model_ = model;}

            /** The health of the ship; it starts with the number of the record of the ship. */
            int GetHealth() const{return health_;}

            /** The state of a launcher of the player for the lamps of the panel: 2 charged, 1 charging (0x788a04 to 0x788a65). */
            int GetLauncher(const int launcher) const{
                return launcher >= 0 && torpedoes_.Wait(static_cast<size_t>(launcher)) > 0 ? 1 : 2;
            }

            /**
             * If the mission is won (0x774a37): all the enemies are down, or, in the story, the first one is.
             */
            bool IsMissionComplete(const bool story) const{return enemies_.AllDown() || (story && enemies_.FirstDown());}

            /** The enemies of the stage and how many of them are down: the numbers of TARGET (0xe897a8 and 0xe897ac). */
            int GetTargets() const{return enemies_.Count();}
            int GetTargetsDown() const{return enemies_.CountDown();}

            /**
             * The score (0x789485): the health that the enemies have lost, plus the health of the ship, plus the time
             * that is left if the mission was won (in the units of the clock of the game), minus 100 for each torpedo
             * that missed; never under 0 or over 99999.
             */
            int GetScore(const int time_left) const{
                const int score = enemies_.TotalHealth() - enemies_.RemainingHealth() + health_ + time_left - 100 * torpedoes_.Misses();
                return std::max(0, std::min(99999, score));
            }

            /** Leaves the minigame. */
            void Finish(){finished_ = true;}

            /** Buttons that are held besides the ones of the player (for the tests of the scripts). */
            void SetHeld(const uint16_t buttons){forced_ = buttons;}

            /** The ship: gear, speed, depth in units and the angles; 0 without a ship. */
            int GetGear() const{return ship_ready_ ? ship_.GetGear() : 0;}
            int GetSpeed() const{return ship_ready_ ? ship_.GetSpeed() : 0;}
            int GetDepth() const{return ship_ready_ ? ship_.GetPosition()[1] >> 12 : 0;}
            /** Stops or goes on with the ship and the enemies (the pause of the game). */
            void SetPaused(const bool paused){paused_ = paused;}

            /** The heading, in 4096 to the turn. */
            int GetYaw() const{return ship_ready_ ? ship_.GetAngles()[1] : 0;}

            /** The time that the game has run, in sixtieths of a second (not while it is paused). */
            int GetTicks() const{return ticks_;}

            /**
             * Where the locked enemy is on the screen, from 0 to 1 across and down: visible, x, y. Not visible when
             * no enemy is locked or it is behind the camera.
             */
            std::tuple<bool, float, float> GetLockScreen() const;

            /**
             * Tells if the last step of the ship was stopped by the edge of the map or by the floor.
             *
             * ff7.exe (0x78f3b2) raises the warning light of the upper left corner in both cases.
             */
            bool IsBlocked() const{return ship_ready_ && ship_.IsBlocked();}

            /**
             * The warning lights of the panels, as the flags of the installer's pieces (0x1000, 0x2000 and 0x4000):
             * the one of the upper left corner when the ship is stopped by the edge of the map or by the floor, the
             * first of the middle when the sonar has shown an enemy that is still there (0x7890df, bit 0x400), and the
             * second when a shot of an enemy is in the water (0x788e96, bit 0x800), at any distance.
             */
            int GetWarnings() const{
                if (!ship_ready_) return 0;
                int warnings = ship_.IsBlocked() ? 0x1000 : 0;
                for (const auto& enemy : enemies_.Get()){
                    if (!enemy.gone && enemy.lock != 0){
                        warnings |= 0x2000;
                        break;
                    }
                }
                for (const auto& shot : shots_.Get()){
                    if ((shot.state & (SubmarineTorpedoes::GUIDED | SubmarineTorpedoes::STRAIGHT)) != 0){
                        warnings |= 0x4000;
                        break;
                    }
                }
                return warnings;
            }

            /** The pitch (the nose up is positive), in 4096 to the turn. */
            int GetPitch() const{return ship_ready_ ? ship_.GetAngles()[0] : 0;}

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

            /** Rebuilds the terrain when the window of cells around the ship has moved (see SubmarineTerrain). */
            void UpdateTerrain();
            Ogre::SceneNode* CreateShip(const Ship& ship, const size_t number);
            void DestroyScene();
            void UpdateCamera();
            void UpdateShip();
            void UpdateEnemies();

            /**
             * Draws the marks of the contacts of the sonar as the game does (0x784b7e and 0x7851b0): for each enemy that
             * the sonar has shown, a hollow square in the colour of its state, whose size on the screen gets smaller
             * with the distance to the ship, and a line down from it.
             */
            void UpdateContacts();

            /** Fires a torpedo at the locked enemy, and moves them all one frame. */
            /** The direction that the ship looks in, in 1/4096 (the length is 4096). */
            std::array<int, 3> ShipFront() const;

            void StepTorpedoes(const uint16_t held, const SubmarineShip::Floor& floor);

            void UpdateTorpedoes();

            /** The enemies shoot and the shots fly; the mines blow up on the ship, and the health goes down. */
            void StepEnemyFire(const SubmarineShip::Floor& floor);

            /**
             * Starts the two loops of the game (0x7755f1, 0x77560e) and the sound of the first pulse of the sonar, with
             * the volumes of the channels (0x775548).
             */
            void StartSounds();

            /**
             * The end of the mission (0x774b9b, 0x774bc9): all the channels fade to nothing in the time that the exe
             * says, and the loops and the alarm are not updated any more (0x77487b to 0x774899, 0x7748b3).
             */
            void EndSounds();

            /**
             * The name of the file of a sound that the exe gives by number: the number is the place in its table of
             * sounds, counted from 1 (0x73b320), so the file is the one before it, as for the sounds of the fields.
             */
            std::string SoundName(const char* constant) const;

            /**
             * The sounds of one frame: the pulse of the sonar, the launch of a torpedo, the hits, and the volume and
             * pan of the two loops, that follow how near the enemies and the shots are (0x7890df, 0x788e96).
             */
            void UpdateSounds();

            /**
             * The volume and the pan of a loop from the distances and sides of what is near it, as the game computes
             * them: the nearness is the cutoff minus the distance in units, and the nothing near is a volume of 1.
             */
            void SetLoop(const int channel, const int cutoff, const std::vector<std::pair<int, int>>& near);

            /**
             * Adds the trail of each torpedo of a group to the ribbons, as the game draws them (0x79365d): a ribbon
             * through the place of the torpedo and the five places that it remembers, as wide as the vector that
             * the roll of the torpedo gives, and with the colours of its state fading along it.
             */
            void AddRibbons(const SubmarineTorpedoes& group);

            /** Puts the mines in the sea at random, and their nodes. */
            void PlaceMines();

            /** Hides the mines that blew up. */
            void UpdateMines();
            int Floor(int column, int row) const;
            static uint16_t ReadButtons();

            std::vector<Model> models_;
            std::vector<std::string> map_;
            std::vector<Ship> ships_;
            SubmarineEnemies enemies_;
            std::vector<Ogre::SceneNode*> enemy_nodes_;
            bool running_ = false;
            bool paused_ = false;
            bool finished_ = false;
            Ogre::SceneNode* root_ = nullptr;
            std::vector<Ogre::MovableObject*> objects_;
            SubmarineTerrain terrain_;
            Ogre::ManualObject* terrain_object_ = nullptr;
            SubmarineTerrain::Window terrain_window_{-1, -1};
            Ogre::Vector3 position_;
            float yaw_ = 0;
            float pitch_ = 0;
            Ogre::Vector3 camera_position_;
            Ogre::Quaternion camera_orientation_;
            Ogre::Radian camera_fov_;
            SubmarineShip ship_;
            SubmarineTorpedoes torpedoes_;
            /** The shots of the enemies are torpedoes too, that follow the ship. */
            SubmarineTorpedoes shots_;
            /** The trails of the torpedoes and the shots, drawn again in each frame. */
            Ogre::ManualObject* ribbon_object_ = nullptr;
            uint32_t ribbon_vertices_ = 0;
            Ogre::ManualObject* contact_object_ = nullptr;
            SubmarineMines mines_;
            /** The mines, all in one object that is built again each frame with the ones that the sonar shows. */
            Ogre::ManualObject* mine_object_ = nullptr;
            int mine_columns_ = 0;
            int mine_rows_ = 0;
            /** The frames that the mines have been drawn (0xeb2e08), that give the fade of their colour. */
            uint32_t mine_frames_ = 0;
            int mine_model_ = -1;
            int health_ = 0;
            /** Whether the fire button was down in the last frame. */
            bool fire_held_ = false;
            /** What happened in the frame that the sounds follow: a launch, and the ship that hit a mine. */
            bool launched_ = false;
            bool ship_mine_hit_ = false;
            bool sounds_started_ = false;
            /** True when the mission ended, and what the alarm is doing: it plays on the fifth channel. */
            bool ended_ = false;
            bool alarm_playing_ = false;
            bool ship_ready_ = false;
            SubmarineCamera camera_;
            SubmarineShake shake_;
            bool camera_ready_ = false;
            /** The buttons of the last frame, to find the ones that went down. */
            uint16_t previous_held_ = 0;
            bool driving_ = false;
            uint16_t forced_ = 0;
            double time_ = 0;
            /** The time that the game has run, in sixtieths of a second. */
            int ticks_ = 0;
            Ogre::SceneNode* ship_node_ = nullptr;
            float far_clip_ = 0;
            float near_clip_ = 0;
    };
}
