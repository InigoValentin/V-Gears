/*
 * Copyright (C) 2022 The V-Gears Team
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

#include <OgreFrameListener.h>
#include <OgreSingleton.h>
#include <OgreVector3.h>
#include <map>
#include <set>
#include <tuple>
#include <vector>
#include "common/TypeDefine.h"
#include "engine/WorldMapInterface.h"
#include "modules/worldmap/WorldmapEncounters.h"
#include "modules/worldmap/WorldmapSnow.h"
#include "modules/worldmap/WorldmapMinimap.h"
#include "modules/worldmap/WorldmapParticles.h"
#include "modules/worldmap/WorldmapSky.h"
#include "modules/worldmap/WorldmapTerrain.h"

class Entity;
class EntityModel;

namespace VGears {

    /**
     * The world map module.
     */
    class WorldmapModule :
      public Ogre::Singleton<WorldmapModule>, public Ogre::FrameListener, public WorldMapInterface{

        public:

            enum class VehicleType{
                ON_FOOT,
                CHOCOBO,
                BUGGY,
                HIGHWIND,
                SUBMARINE,
                TINY_BRONCO
            };

            WorldmapModule();

            virtual ~WorldmapModule();

            /**
             * Initializes the world map module
             *
             * @param[in] map_id 0 is the overworld (WM0), 1 is WM2 and 2 is WM3. If another map
             * was already loaded, it is replaced.
             */
            void Init(const int map_id = 0);
            void Suspend() override;

            bool frameStarted(const Ogre::FrameEvent& event) override;

            void ClearVehicleTerrains();
            void AddVehicleTerrain(const char* terrain_name);
            Ogre::String GetTerrainTypeUnderEntity(const char* entity_name) const override;
            int GetTerrainTriangleUnderEntity(const char* entity_name) const override;
            bool UnboardVehicle(const char* vehicle_name);

            /**
             * Takes the submarine that the player drives in WM2 back to WM0, as a script does.
             *
             * @return True if it surfaces.
             */
            bool SurfaceSubmarine();

            /**
             * Loads the current map again in the next frame, with the entry that the scripts have then.
             * It is not done at once, as a script of the map asks for it while it runs.
             */
            void RequestReload();

            /**
             * Hides the world map and stops it while a battle is on.
             */
            void PauseForBattle() override;

            /**
             * Shows the world map again after a battle.
             */
            void ResumeAfterBattle() override;

            /**
             * Prevents or allows random encounters (the SetBattleLock opcode).
             *
             * @param[in] locked True to prevent them.
             */
            void SetEncountersLocked(const bool locked);

            /**
             * Moves the model of a world map entity up or down, in world units, without moving
             * the entity. It is for finding the right height of a model.
             *
             * @param[in] entity_name Name of the entity, like "WorldMapSubmarine".
             * @param[in] y Height of the model. Negative is down, 0 is the position of the entity.
             */
            void SetModelOffset(const char* entity_name, const float y);

            /**
             * Lowers the model of the entity that the player controls in the forest, the jungle, the swamp and the river crossings.
             *
             * ff7.exe (0x758495) puts the entities of the player (walking, Chocobo, Buggy and Tiny Bronco) 192 game
             * units under the ground in the forest and the jungle, so the feet are hidden by the trees, and 64 in the swamp and the
             * river crossings. Only the model is lowered.
             *
             * @param[in] model The model of the entity that is controlled.
             */
            void UpdateTerrainLowering(EntityModel* model);

            /**
             * Puts a world map entity at a fixed height of the world, keeping its x and z.
             *
             * @param[in] entity_name Name of the entity, like "WorldMapemerald_30".
             * @param[in] y Height in world units, not relative to the ground.
             */
            void SetEntityAltitude(const char* entity_name, const float y);

            /**
             * Sets where an entity of the overworld appears when the map is loaded, instead of its
             * default spawn point. It is used by the debug data, see debug_data.lua.
             *
             * @param[in] entity_name Name of the entity: "Cloud", "Chocobo", "Highwind", "Buggy",
             * "Submarine" or "TinyBronco".
             * @param[in] x Position in X, in world units.
             * @param[in] z Position in Z, in world units.
             */
            void SetSpawn(const char* entity_name, const float x, const float z);
            /// Sets a movement speed (world units per second) by name: walk, chocobo, buggy, tiny_bronco,
            /// highwind or submarine (WorldMapSettings.speed in world_settings.lua).
            void SetSpeed(const char* name, const float speed);
            /// Sets how far the model of the player goes under the ground (game units, 4096 for each world unit) on a
            /// terrain: forest, jungle, swamp or river_crossing (WorldMapSettings.lowering in world_settings.lua).
            void SetLowering(const char* name, const float units);
            /// Sets the camera of a vehicle by name (the ones of the speeds, submarine_underwater for the submarine
            /// of WM2 and scene for the entities of the scenes): distance to the vehicle in world units and angle
            /// over the ground in degrees (WorldMapSettings.camera in world_settings.lua). It replaces the views of
            /// ff7.exe for that vehicle.
            void SetCamera(const char* name, const float distance, const float pitch_degrees);

            /**
             * Sets where the fog of the overworld begins and where it hides everything, which takes the
             * colour of the horizon of the sky.
             *
             * @param[in] start Distance from the camera, in world units.
             * @param[in] end Distance from the camera, in world units. 0 for no fog.
             */
            void SetFog(const float start, const float end);

            /**
             * Hides a vehicle of the overworld that the story hasn't given yet: it is not visible,
             * solid nor talkable, so it can't be boarded. Has to be called before the map is created.
             *
             * @param[in] entity_name Name of the vehicle: "Chocobo", "Highwind", "Buggy",
             * "Submarine" or "TinyBronco".
             */
            void SetVehicleHidden(const char* entity_name);

            /**
             * Enters a world map from a field: the map is always built again (its entities, scripts and
             * models are for the story of now), unlike Init, which keeps the one that was suspended.
             *
             * @param[in] map_id Map to enter, 0 WM0, 1 WM2, 2 WM3.
             */
            void Enter(const int map_id);

            /**
             * Creates a model of the world that the scripts place (scenery like the rocket or the
             * Gold Saucer), at a position of the world. The model is not solid.
             *
             * @param[in] name Name of the entity, without the prefix "WorldMap".
             * @param[in] hrc Name of the HRC file of the model, like "cfc".
             * @param[in] x Position in X, in world units.
             * @param[in] z Position in Z, in world units.
             * @param[in] raw_scale Scale that the game stores with the model: 0x200 is 1.
             * @param[in] direction Direction that the script gives, from 0 to 255 for a full turn.
             * @param[in] rotation_x Rotation of the model itself in X, in degrees.
             * @param[in] rotation_y Rotation of the model itself in Y, in degrees.
             * @param[in] rotation_z Rotation of the model itself in Z, in degrees.
             */
            void AddWorldModelFromScript(
              const char* name, const char* hrc, const float x, const float z, const int raw_scale,
              const int direction, const float rotation_x, const float rotation_y,
              const float rotation_z
            );

            /**
             * Sets the orientation of the model of a world map entity, in degrees. It's the
             * orientation of the model itself, so the heading of the entity is added to it. It is
             * for finding the right orientation of a model.
             *
             * @param[in] entity_name Name of the entity, like "WorldMapHighwind".
             * @param[in] x Rotation in X.
             * @param[in] y Rotation in Y.
             * @param[in] z Rotation in Z.
             */
            void SetModelOrientation(const char* entity_name, const float x, const float y, const float z);
            /// Turns a model of the scripts to a direction of the game (a full turn is 256).
            void SetModelHeading(const char* entity_name, const float direction);
            /// The direction of the game (0 to 255) that a model faces, 0 if it doesn't exist.
            int GetModelHeading(const char* entity_name);

            /**
             * Sets the progress of the story, which the init script of the map gives and the shape of the
             * terrain depends on. Only before the terrain is loaded.
             *
             * @param[in] progress 0 to 4.
             */
            void SetTerrainProgress(const int progress);

            /// Rotation of the camera around the active entity, in radians.
            float GetCameraYaw() const;
            /// Sets the rotation of the camera around the active entity, in radians.
            void SetCameraYaw(const float yaw);

            /// View of the camera (see CAMERA_VIEW_TILTS): 0 high and to the north, 1 low and to the north, 2 low
            /// and turned with L1 and R1, 3 the one of the Highwind.
            int GetCameraView() const;

            /**
             * Changes the view of the camera, which moves to it. Views 0 and 1 turn back to the north, but not in
             * the snow map (WM3).
             *
             * @param[in] view 0 to 3, the higher bits are ignored.
             */
            void SetCameraView(const int view);
            /**
             * Sets the height of an entity that the scripts move up and down.
             *
             * @param[in] entity_name Name of the entity.
             * @param[in] height Height in world units: over the ground, or of the world.
             * @param[in] absolute True if the height is of the world, and the entity doesn't follow the
             * ground when it moves.
             */
            void SetEntityHeight(const char* entity_name, const float height, const bool absolute);

            /**
             * Plays an animation that a script asks for. The animations of the vehicles that the module plays
             * stop until the first one is played in a loop. Cloud on foot is shown with his world model.
             *
             * @param[in] entity_name Name of the entity.
             * @param[in] index Position of the animation in the model, negative to give it back to the module.
             * @param[in] loop True to repeat it.
             */
            void PlayWorldAnimation(const char* entity_name, const int index, const bool loop);

            /// Starts or stops the shaking of the screen.
            void SetScreenShake(const bool shake);

            /**
             * Sets the camera that a script moves.
             *
             * @param[in] distance Distance to the entity in world units, 0 for the camera of the entity.
             * @param[in] pitch_degrees Angle over the ground.
             */
            void SetCameraOverride(const float distance, const float pitch_degrees);

            /**
             * Gets the type of terrain at a position of the map.
             *
             * @param[in] x Position in X, in world units.
             * @param[in] z Position in Z, in world units.
             * @return Name of the type, empty if there is no ground.
             */
            std::string GetTerrainTypeAt(const float x, const float z) const;

            /**
             * Draws the wake of the Midgar Zolom: it stays behind the positions that are given.
             *
             * @param[in] x Where it is now, in X.
             * @param[in] z Where it is now, in Z.
             * @param[in] heading Where it goes, in radians.
             * @param[in] visible False to remove it.
             */
            void SetWake(const float x, const float z, const float heading, const bool visible);

            /// Starts an effect of particles on an entity.
            void PlayEntityEffect(const char* entity_name, const int effect);
            /// Repeats an effect on an entity, in the slot 0 or 1, every some frames.
            void StartEntityTrail(
              const int slot, const char* entity_name, const int effect, const int interval
            );
            /// Stops the effect of a slot.
            void StopEntityTrail(const int slot);

            /**
             * Tints the sky and the world, as the lights of the points of the map do near them.
             *
             * @param[in] amount How much of the light there is, 0 to 1.
             * @param[in] ambient Colour of the world, as 0xRRGGBB.
             * @param[in] sky_top Colour of the top of the sky.
             * @param[in] sky_horizon Colour of the horizon.
             */
            void SetPointLight(
              const float amount, const int ambient, const int sky_top, const int sky_horizon
            );

            /**
             * Sets who is seen on the map, before it is loaded.
             *
             * @param[in] leader 0 Cloud, 1 Tifa, 2 Cid.
             */
            void SetLeader(const int leader);

            /// Sets the level of Cloud for the battles with Yuffie, 0 if she can't be found.
            void SetYuffieLevel(const int level);

            /// Sets how much the party attracts Chocobos on their tracks, 0 to 32.
            void SetChocoboLure(const int lure);

            /**
             * Adds a colour to a model, as the game does with the Chocobos and the submarines of other colours.
             *
             * @param[in] entity_name Name of the entity.
             * @param[in] red What is added to the red, -1 to 1.
             * @param[in] green What is added to the green.
             * @param[in] blue What is added to the blue.
             */
            void SetEntityColour(const char* entity_name, const float red, const float green, const float blue);

            /// Shows or hides the Meteor in the sky.
            void SetSkyMeteor(const bool meteor);

            /// Ends the effects that the scripts started: shaking, camera and animations.
            void ResetEffects();

            /**
             * Gets the name of the entity of a snow pole.
             *
             * @param[in] index Index of the pole, the oldest one is 0.
             * @return The name, empty if there is no such pole.
             */
            std::string GetSnowPoleName(const int index) const;
            /// Places a snow pole in a position of the map.
            void PlaceSnowPoleAt(const float x, const float z);

            /**
             * Gets the script ID of the terrain triangle under an entity.
             *
             * @param[in] entity_name Name of the entity.
             * @return The ID (3 to 7 are the ones with a function), 0 if there is none.
             */
            int GetTriangleFunctionUnderEntity(const char* entity_name) const;

            /**
             * Moves an entity over the terrain for a script of the world, whatever terrain it is.
             * It keeps its height over the ground.
             *
             * @param[in] entity_name Name of the entity.
             * @param[in] x Distance in X.
             * @param[in] z Distance in Z.
             * @return True if it was moved, false if there is no entity or no terrain there.
             */
            bool MoveEntity(const char* entity_name, const float x, const float z);

            /**
             * Checks if the events of the world have to wait: a menu is open or a battle is going on.
             *
             * @return True if they have to.
             */
            bool IsEventPaused() const;

            /**
             * Checks if the world map is the module that is running (a battle on it counts).
             *
             * @return True if it is.
             */
            bool IsActive() const;

            /**
             * Removes the world map and everything in it (the game over screen does it before going
             * back to the begin menu). Nothing happens if no map is loaded.
             */
            void Close();

            /**
             * Retrieves the loaded map.
             *
             * @return 0 for WM0, 1 for WM2, 2 for WM3, -1 if there is none.
             */
            int GetMapId() const;

            /**
             * Retrieves the region (area of the map) under the entity that the player controls.
             *
             * @return The region, -1 if it is unknown.
             */
            int GetRegion() const;

            /**
             * Checks if the state of the world can be saved now: not in a battle, a dive, a surfacing or
             * a scripted scene.
             *
             * @return True if it can.
             */
            bool CanSave() const;

            /**
             * Retrieves what a saved game keeps of an entity.
             *
             * @param[in] entity_name Name of the entity, like "WorldMapCloud".
             * @param[in] overworld True for the state that an entity of WM0 has while another map is
             * loaded, false for the entity of the loaded map.
             * @return If it was found, x, y, z, direction (0 to 255) and flags (1 visible, 2 solid, 4
             * talkable).
             */
            std::tuple<bool, float, float, float, int, int> GetEntityState(
              const char* entity_name, const bool overworld
            ) const;

            /**
             * Sets what a saved game keeps of an entity (see GetEntityState).
             */
            void SetEntityState(
              const char* entity_name, const bool overworld, const float x, const float y, const float z,
              const int direction, const int flags
            );

            /**
             * Forgets the state of the entities of WM0 that is kept while another map is loaded.
             */
            void ClearOverworldState();

            /**
             * Puts the camera behind the entity that the player controls, without moving to it.
             */
            void SnapCamera();

        private:

            void DestroyWorldMap();
            /**
             * State of an entity of the overworld, kept while another map is loaded.
             */
            struct EntityState{
                Ogre::String name;
                Ogre::Vector3 position;
                Ogre::Quaternion orientation;
                bool visible;
                bool solid;
                bool talkable;
            };

            /**
             * Saves the state of the entities of the overworld, to restore it when it is loaded
             * again.
             */
            void SaveOverworldSnapshot();

            /**
             * Puts the entities of the overworld where they were when the snapshot was saved.
             */
            void RestoreOverworldSnapshot();

            /**
             * Gets the spawn point of an entity: the one that the debug data sets, or the default.
             */
            Ogre::Vector3 GetSpawn(
              const Ogre::String& entity_name, const Ogre::Vector3& default_spawn
            ) const;

            /// Spawn points that replace the default ones.
            std::map<Ogre::String, Ogre::Vector2> spawn_overrides_;

            /// Vehicles that the story hasn't given.
            std::set<Ogre::String> hidden_vehicles_;

            void CreatePlayer();
            void CreateCompanionModels();
            void AddWorldModel(
                const Ogre::String& name, const Ogre::String& mesh_name,
                const Ogre::Vector3& desired_position, Ogre::Real target_size,
                const Ogre::Quaternion& orientation,
                Ogre::Real collision_radius_scale = 1.0f,
                bool talkable = false,
                Ogre::Real explicit_scale = 0.0f
            );
            void UpdateCamera(Ogre::Real delta_time, bool snap_to_player);

            /**
             * Sets the current vehicle from the entity that the player controls.
             *
             * @param[in] active_entity The entity that the player controls.
             * @return False if it is not Cloud nor a vehicle (an entity of a scripted scene).
             */
            bool UpdateCurrentVehicle(const ::Entity* active_entity);

            /**
             * Tells the scripts the vehicle, so they play the music of the map.
             *
             * @param[in] delta_time Seconds since the last frame.
             */
            void UpdateMusic(const Ogre::Real delta_time);

            /**
             * Does what the cancel and action buttons do: unboard, surface, dive or place a snow pole.
             *
             * @param[in] active_entity The entity that the player controls.
             * @return True if the map changed, so the entities are not valid anymore.
             */
            bool HandleActionButtons(::Entity* active_entity);

            /**
             * Gets the model of the entity that the player controls.
             *
             * @param[in] active_entity The entity that the player controls.
             * @return Its model.
             */
            EntityModel* GetActiveModel(const ::Entity* active_entity) const;

            /**
             * Rotates the camera, with the buttons or by itself in the snow map.
             *
             * @param[in] delta_time Seconds since the last frame.
             */
            void UpdateCameraRotation(const Ogre::Real delta_time);

            /**
             * Moves the entity that the player controls over the ground, with the movement keys.
             *
             * @param[in] active_entity The entity that the player controls.
             * @param[in] active_model Its model, which is turned to the direction of the movement.
             * @param[in] delta_time Seconds since the last frame.
             * @return True if it moved.
             */
            bool UpdateWalking(::Entity* active_entity, EntityModel* active_model, const Ogre::Real delta_time);

            /**
             * Tells if an entity that the player controls goes a bit to a side when it can't go straight (SLIDE_ANGLE): on
             * foot and in every vehicle but the Highwind.
             *
             * @param[in] entity The entity that the player controls.
             * @return True if it can go to a side.
             */
            bool CanSlide(const ::Entity* entity) const;

            /// Snow map (WM3): puts a pole where the player is (only 4 poles exist, the oldest goes away).
            void PlaceSnowPole();
            bool FindWalkableSurface(
                            const Ogre::Vector3& position, Ogre::Vector3& surface,
                            bool grass_only = false, bool require_walkable = true,
                            uint8* walkability_type = nullptr,
                            size_t* triangle_index = nullptr
            ) const;
            bool IsActiveTerrainAllowed(uint8 walkability_type) const;
            /**
             * Runs the function of a triangle when it is entered, if it changed.
             */
            void EnterTriangle(const TerrainTriangle& triangle);

            /**
             * Plays the animation that each vehicle has in its state: parked, boarded, or boarded
             * and moving.
             *
             * @param[in] moving True if the active entity is moving.
             */
            void UpdateVehicleAnimations(const bool moving);

            /**
             * Shows Cloud on the Chocobo while it's ridden, moving with it.
             *
             * @param[in] active_entity The entity that the player controls.
             * @param[in] moving True if it's moving.
             */
            void UpdateChocoboRider(const ::Entity* active_entity, const bool moving);

            /**
             * Takes the submarine from WM0 to WM2, if it is over deep water inside the underwater
             * map. It keeps the position and the heading.
             *
             * @param[in] submarine The submarine. The entities are replaced if it dives.
             * @return True if it dived.
             */
            bool DiveToUnderwaterMap(EntityModel* submarine);

            /**
             * Takes the submarine from WM2 back to WM0, if the same position is deep water in
             * WM0. It keeps the position and the heading.
             *
             * @param[in] submarine The submarine. The entities are replaced if it surfaces.
             * @return True if it surfaced.
             */
            bool SurfaceToOverworld(EntityModel* submarine);

            /**
             * Starts the animation of a dive or a surfacing: the submarine goes under the surface
             * (or up), the screen fades to black, the map changes, and the screen fades back while
             * the submarine arrives. The request of the dive or the surfacing has to be set.
             *
             * @param[in] dive True for a dive from WM0 to WM2, false for a surfacing.
             * @param[in] submarine The submarine.
             */
            void BeginTransition(const bool dive, EntityModel* submarine);

            /**
             * Moves the animation of the dive or the surfacing forward. It changes the map in the
             * middle of it.
             *
             * @param[in] delta_time Seconds since the last frame.
             */
            void UpdateTransition(const Ogre::Real delta_time);

            /**
             * Ends the animation: the screen is shown and the player can move again.
             */
            void EndTransition();

            /**
             * Puts the submarine at the position of a surfacing and makes it the one in control.
             */
            void PlaceSurfacedSubmarine();

            /**
             * Moves a flying vehicle: forward with the action button, left and right turn, up and
             * down change the height.
             *
             * @param[in] entity The vehicle.
             * @param[in] delta_time Seconds since the last frame.
             * @param[in] highwind True for the Highwind, false for the submarine of WM2.
             */
            void UpdateFlight(EntityModel* entity, const Ogre::Real delta_time, const bool highwind);

            /**
             * Gets the name of a vehicle in the scripts (WorldMapSettings).
             *
             * @param[in] vehicle The vehicle.
             * @return Its name, "walk" on foot.
             */
            static const char* GetVehicleScriptName(const VehicleType vehicle);

            void TriggerTriangleFunction(const TerrainTriangle& triangle);

            /// Surfaces of the loaded map.
            WorldmapTerrain terrain_;
            /// Random battles.
            WorldmapEncounters encounters_;
            /// What is special in the snow map (WM3).
            WorldmapSnow snow_;
            /// Sky of the overworld.
            WorldmapSky sky_;
            /// Map over the screen.
            WorldmapMinimap minimap_;
            bool select_was_pressed_ = false;
            bool sky_meteor_ = false;
            bool screen_shake_ = false;
            /// Camera that a script moves, if the distance is not 0.
            float camera_override_distance_ = 0.0f;
            float camera_override_pitch_ = 0.0f;
            /// Entities whose height is of the world.
            std::set<std::string> absolute_height_entities_;
            /// Entities that play an animation of a script.
            std::set<const EntityModel*> scripted_animations_;
            /// Who is seen on the map: 0 Cloud, 1 Tifa, 2 Cid.
            int leader_ = 0;
            /// Name of the mesh of the world model of the leader.
            Ogre::String GetLeaderWorldMesh() const;
            /// Plays the standing or walking animation of the player.
            void PlayPlayerAnimation(const bool walking);

            /// Particles of the effects, and the wake of the Zolom.
            WorldmapParticles particles_;
            /// What tints the world while a light of the map is near.
            Ogre::ManualObject* tint_ = nullptr;
            void SetWorldTint(const Ogre::ColourValue& colour);
            /// True while the world model of Cloud plays an animation in his place.
            bool cloud_animating_ = false;

            /// Moves the camera at random while the screen shakes.
            void ApplyScreenShake(Ogre::Camera* camera);
            /// Draws the sky and the map over the screen.
            void UpdateScenery(const float delta_time);
            void HideScenery();
            bool paused_for_battle_;
            /// Progress of the story that the terrain is loaded for.
            int terrain_progress_ = 0;
            /// Seconds that the walking animation goes on after a script has moved the entity.
            float scripted_move_timer_ = 0.0f;

            EntityModel* player_entity_;
            EntityModel* highwind_entity_;
            EntityModel* buggy_entity_;
            EntityModel* chocobo_entity_;

            /**
             * Cloud on the back of the Chocobo, only visible while it's being ridden.
             */
            EntityModel* chocobo_rider_;
            EntityModel* submarine_entity_;
            EntityModel* tiny_bronco_entity_;
            VehicleType current_vehicle_;
            std::vector<uint8> active_vehicle_terrain_types_;
            Ogre::Real player_height_offset_;
            int active_function_mesh_index_;
            int active_function_id_;
            /// Loaded map ID, -1 if none.
            int map_id_;
            /// Rotation of the camera around the active entity that the controls turn and the movement follows, in
            /// radians. Positive is to the right.
            float camera_yaw_;
            /// The rotation that the camera has: it goes after camera_yaw_ a part of the way each frame.
            float camera_yaw_drawn_;
            /// View of the camera (see CAMERA_VIEW_TILTS). It is kept between maps, and saved.
            int camera_view_ = 0;
            /// True while L2 or R2 were pressed in the last frame.
            bool camera_toggle_was_pressed_ = false;
            /// Distance of the camera to the entity, in world units, and angle over the ground, in radians, as they
            /// move to the ones of the view.
            float camera_distance_ = 0.0f;
            float camera_pitch_ = 0.0f;
            /// Row of the screen (of 240) where the entity is, as it moves to the one of the view.
            float camera_row_ = 120.0f;
            /// Height of the entity that the camera looks at, which follows the real one slowly.
            float camera_height_ = 0.0f;
            /// From 0 to 1 while the camera changes to the one of the Highwind, and back.
            float camera_flight_progress_ = 0.0f;

            /// Side (1 or -1) that the player went to the last time that it couldn't go straight.
            float slide_side_ = 1.0f;
            /// True while the active entity is a flying vehicle.
            bool flight_active_;
            /// Flying vehicle that the flight state belongs to.
            EntityModel* flight_entity_;
            /// Rotation of the vehicle around the vertical axis, in radians.
            float flight_heading_;
            /// Height of the vehicle.
            float flight_y_;
            bool initialized_;
            bool frame_listener_attached_;
            bool cancel_was_pressed_;
            bool confirm_was_pressed_;
            /// Seconds since the music was checked, and the vehicle it was checked with.
            float music_timer_ = 1.0f;
            VehicleType music_vehicle_ = VehicleType::ON_FOOT;
            /// Speeds set by the scripts, by name (the ones that are not set use the default ones).
            std::map<std::string, float> speeds_;
            /// How far the model of the player goes under the ground on each terrain, in game units.
            std::map<std::string, float> lowering_ = {
              {"forest", 192.0f}, {"jungle", 192.0f}, {"swamp", 64.0f}, {"river_crossing", 64.0f}
            };
            float GetSpeed(const char* name, float default_speed) const;
            struct CameraSettings{
                float distance;
                float pitch_degrees;
            };
            /// Cameras set by the scripts, by name (the ones that are not set use the default one).
            std::map<std::string, CameraSettings> camera_settings_;
            enum class TransitionStage{
                /// No animation going on.
                NONE,
                /// The submarine moves away, in the map where it was.
                LEAVING,
                /// The screen goes black.
                FADING_OUT,
                /// The submarine comes into the new map and the screen is shown again.
                ARRIVING
            };
            TransitionStage transition_stage_;
            /// True for a dive, false for a surfacing.
            bool transition_dive_;
            float transition_timer_;
            /// Heights where the submarine is moving between in the current stage.
            float transition_start_y_;
            float transition_target_y_;
            /// State of the entities of WM0 while WM2 is loaded.
            std::vector<EntityState> overworld_snapshot_;
            /// A surfacing to WM0 is going on: the submarine appears at the position and heading
            /// below.
            bool surface_requested_;
            Ogre::Vector3 surface_position_;
            float surface_heading_;
            /// A dive to WM2 is going on: the submarine appears at the position and heading below.
            bool dive_requested_;
            Ogre::Vector3 dive_position_;
            float dive_heading_;
            /// The map has to be loaded again, {@see RequestReload}.
            bool reload_requested_;
            /// Distances of the fog of the overworld, {@see SetFog}.
            float fog_start_ = 8.0f;
            float fog_end_ = 24.0f;
            /// Names of the entities of the models of the map.
            std::vector<std::string> world_entities_;

            /**
             * Notes that a script has moved an entity, for the walking animation of the player.
             *
             * @param[in] entity The entity that moved.
             */
            void MarkScriptedMove(const ::Entity* entity);

            /**
             * Finds the bone of a model that is furthest ahead.
             *
             * @param[in] entity The entity of the model.
             * @param[in] forward Direction in which the entity faces.
             * @param[out] front Position of the bone in the world.
             * @return True if the model has bones.
             */
            bool FindModelFront(EntityModel* entity, const Ogre::Vector3& forward, Ogre::Vector3& front);

            /**
             * Sets the fog of the current map, or none while it isn't seen.
             *
             * @param[in] visible True if the map is seen.
             */
            void ApplyFog(const bool visible);

            /**
             * Lowers the models with the ground, which bends down further away.
             *
             * @param[in] camera The camera, placed for the frame.
             * @param[in] active_entity The entity of the player, which is not lowered.
             * @param[in] bend_start Where the ground starts to bend, as in {@see WorldmapBend::Set}.
             * @param[in] pixels_per_unit Pixels of the screen for a unit of x / depth, as in {@see WorldmapBend::Set}.
             */
            void LowerModels(
              const Ogre::Camera* camera, const ::Entity* active_entity, const float bend_start,
              const float pixels_per_unit
            );

            /**
             * Keeps a map that wraps around as if it had no edges: puts the active entity back inside of
             * the map when it leaves it, with the camera, and everything else at its copy closest to it.
             */
            void WrapWorld();
    };

}
