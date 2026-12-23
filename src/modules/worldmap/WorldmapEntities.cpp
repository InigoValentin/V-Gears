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

#include "modules/worldmap/WorldmapModule.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <OgreEntity.h>
#include <OgreException.h>
#include <OgreLogManager.h>
#include <OgreSceneNode.h>
#include "engine/entity/EntityManager.h"
#include "engine/entity/EntityModel.h"
#include "modules/worldmap/WorldmapConstants.h"
#include "modules/worldmap/WorldmapData.h"

namespace VGears {

    using namespace Ogre;

    /// How much the model of the submarine is under the surface of the water in WM0, in world
    /// units. Found by looking at it.
    static const float SUBMARINE_SUBMERGED_DEPTH = 0.09f;

    /**
     * Moves the model of an entity up or down, without moving the entity.
     *
     * The model is scaled to the size of the world, so the offset has to be divided by that scale
     * to be in world units.
     *
     * @param[in] entity The entity.
     * @param[in] offset Distance in world units. Negative is down.
     */
    static void SetModelHeightOffset(EntityModel* entity, const float offset){
        Ogre::SceneNode* model_node = entity->GetModel()->getParentSceneNode();
        float scale = 1.0f;
        if (model_node->getParentSceneNode() != nullptr){
            scale = model_node->getParentSceneNode()->_getDerivedScale().y;
        }
        if (scale <= 0.0f) scale = 1.0f;
        model_node->setPosition(Ogre::Vector3(0.0f, offset / scale, 0.0f));
    }

    /// Height over the ground where the submarine starts, so it floats.
    static const float SUBMARINE_START_CLEARANCE = 0.3f;

    void WorldmapModule::CreatePlayer(){
        Ogre::Vector3 requested_spawn = GetSpawn("Cloud", Ogre::Vector3(42.0f, 0.0f, 36.5f));
        Ogre::Vector3 spawn_position;
        bool spawn_found;
        if (map_id_ == 0){
            // A given spawn point (from a field exit) can be on any terrain, like a town or a forest.
            const bool given_spawn = spawn_overrides_.find("Cloud") != spawn_overrides_.end();
            spawn_found = given_spawn
              ? FindWalkableSurface(requested_spawn, spawn_position, false, false)
              : FindWalkableSurface(requested_spawn, spawn_position, true);
        }
        else{
            // Spawn points of the other maps are unknown: use the walkable triangle closest to the
            // center of the map, or to the position where the submarine dived.
            const Ogre::Vector3 center = dive_requested_ ? dive_position_ : terrain_.GetCenter();
            Ogre::Real best_distance = std::numeric_limits<Ogre::Real>::max();
            // The exact position of the dive, if the submarine can be there.
            const bool exact_dive_position = dive_requested_
              && FindWalkableSurface(dive_position_, spawn_position, false, true);
            if (exact_dive_position) best_distance = 0;
            else for (const TerrainTriangle& triangle : terrain_.GetTriangles()){
                const Ogre::Vector3 centroid
                  = (triangle.vertices[0] + triangle.vertices[1] + triangle.vertices[2]) / 3.0f;
                if (map_id_ == 1 ? (UNDERWATER_HEIGHT_LIMIT_ENABLED
                  && centroid.y + FLIGHT_MIN_CLEARANCE > UNDERWATER_MAX_HEIGHT)
                  : !IsActiveTerrainAllowed(triangle.walkability_type)) continue;
                const Ogre::Real distance = Ogre::Vector2(
                  centroid.x - center.x, centroid.z - center.z
                ).squaredLength();
                if (distance < best_distance){
                    best_distance = distance;
                    requested_spawn = centroid;
                }
            }
            spawn_found = exact_dive_position || (
              best_distance < std::numeric_limits<Ogre::Real>::max()
              && FindWalkableSurface(requested_spawn, spawn_position, false)
            );
        }
        if (!spawn_found){
            LogManager::getSingleton().logMessage(
              "World map " + std::to_string(map_id_) + " has no walkable surface for Cloud's spawn."
            );
            return;
        }

        if (map_id_ == 1){
            // The underwater map is played with the submarine only.
            AddWorldModel(
              "Submarine", "ddd.mesh", spawn_position, From16BitFixedPoint(8182) * 0.1125f,
              Ogre::Quaternion::IDENTITY, 1.0f, false
            );
            submarine_entity_ = static_cast<EntityModel*>(
              EntityManager::getSingleton().GetEntity("WorldMapSubmarine")
            );
            if (submarine_entity_ == nullptr) return;
            player_entity_ = submarine_entity_;
            player_height_offset_ = 0;
            if (dive_requested_){
                // Same heading as in WM0.
                submarine_entity_->GetModel()->getParentSceneNode()->getParentSceneNode()
                  ->setOrientation(Ogre::Quaternion(Ogre::Radian(dive_heading_), Ogre::Vector3::UNIT_Y));
                dive_requested_ = false;
            }
            // It floats over the seabed.
            submarine_entity_->SetPosition(
              submarine_entity_->GetPosition() + Ogre::Vector3(0, SUBMARINE_START_CLEARANCE, 0)
            );
            EntityManager::getSingleton().ScriptSetPlayerEntity("WorldMapSubmarine");
            UpdateCamera(0, true);
            return;
        }

        LogManager::getSingleton().logMessage(
          "Spawning Cloud at "
            + Ogre::StringConverter::toString(spawn_position.x) + ", "
            + Ogre::StringConverter::toString(spawn_position.z)
        );

        // The entity keeps the name of Cloud whoever leads the party. Cloud has the model of the fields, the
        // others the ones of the world, which have the same size and their feet at the origin.
        player_entity_ = EntityManager::getSingleton().AddWorldMapEntity(
          "WorldMapCloud", leader_ == 0 ? "cloud.mesh" : GetLeaderWorldMesh(), spawn_position, Ogre::Degree(0),
          Ogre::Vector3::UNIT_SCALE, leader_ == 0 ? "FIELD_MODELS" : "WORLD_MODELS"
        );
        if (player_entity_ == nullptr) return;
        world_entities_.push_back("WorldMapCloud");

        // Cloud's bounds without animations. The bounds in the mesh can't be used for sizing: the
        // installer enlarges them with the animations' movement, so the model is not culled.
        const Ogre::AxisAlignedBox bounds(
          -8.7473f, -8.1671f, -4.1878f, 7.8685f, 5.6837f, 22.8135f
        );
        const Ogre::Vector3 model_size = bounds.getSize();
        const Ogre::Real model_height = model_size.y;
        if (model_height > 0){
            const Ogre::Real scale = From16BitFixedPoint(8182) * 0.45f * 0.25f * 0.25f
              / model_height;
            player_entity_->setScale(Ogre::Vector3::UNIT_SCALE * scale);
            player_entity_->SetHeight(model_height * scale);
            player_entity_->SetSolidRadius(
              std::max(model_size.x, model_size.z) * scale * 0.5f
            );
            player_entity_->SetCollisionDebugOrientation(
              Ogre::Quaternion(Ogre::Degree(-90), Ogre::Vector3::UNIT_X)
            );
            // Only solid entities can interact with the vehicles.
            player_entity_->SetSolid(true);
            player_height_offset_ = leader_ == 0 ? -bounds.getMinimum().y * scale : 0.0f;
            spawn_position.y += player_height_offset_;
            player_entity_->SetPosition(spawn_position);
            Ogre::AnimationStateSet* animations
              = player_entity_->GetModel()->getAllAnimationStates();
            if (animations == nullptr){
                LogManager::getSingleton().logMessage("The model of the player has no animations.");
            }
            EntityManager::getSingleton().ScriptSetPlayerEntity("WorldMapCloud");
            PlayPlayerAnimation(false);
            // Vehicles and companions are only placed in the overworld.
            if (map_id_ == 0){
                CreateCompanionModels();
                // Coming back from WM2: everything is where it was, except for the submarine.
                if (surface_requested_){
                    RestoreOverworldSnapshot();
                    PlaceSurfacedSubmarine();
                }
                overworld_snapshot_.clear();
            }
            UpdateCamera(0, true);
        }
    }

    void WorldmapModule::SetLeader(const int leader){leader_ = leader == 1 || leader == 2 ? leader : 0;}

    Ogre::String WorldmapModule::GetLeaderWorldMesh() const{
        // The models of Cloud, Tifa and Cid on the world map (types 0 to 2).
        return leader_ == 1 ? "dlb.mesh" : (leader_ == 2 ? "ata.mesh" : "bbe.mesh");
    }

    void WorldmapModule::PlayPlayerAnimation(const bool walking){
        if (player_entity_ == nullptr) return;
        if (leader_ == 0){
            player_entity_->PlayAnimationContinue(walking ? "Walk" : "Idle");
            return;
        }
        // The first animation of the world models is standing, the second one walking.
        const Ogre::String name = player_entity_->GetAnimationName(walking ? 1 : 0);
        if (!name.empty()) player_entity_->PlayAnimationContinue(name);
    }

    void WorldmapModule::AddWorldModel(
      const Ogre::String& name, const Ogre::String& mesh_name,
      const Ogre::Vector3& desired_position, Ogre::Real target_size,
      const Ogre::Quaternion& orientation, Ogre::Real collision_radius_scale,
      bool talkable, Ogre::Real explicit_scale
    ){
        Ogre::Vector3 surface_position;
        if (!FindWalkableSurface(desired_position, surface_position, false, false)){
            LogManager::getSingleton().logMessage(
              "No terrain surface found for world-map model '" + name + "'."
            );
            return;
        }

        EntityModel* entity = nullptr;
        try{
            entity = EntityManager::getSingleton().AddWorldMapEntity(
              "WorldMap" + name, mesh_name, surface_position,
              Ogre::Degree(0), Ogre::Vector3::UNIT_SCALE, "WORLD_MODELS"
            );
        }
        catch (const Ogre::Exception& exception){
            LogManager::getSingleton().logMessage(
              "Failed to load world-map model '" + mesh_name + "': "
                + exception.getDescription()
            );
            return;
        }
        if (entity == nullptr) return;
        world_entities_.push_back("WorldMap" + name);

        const Ogre::Vector3 bounds_size = entity->GetModel()->getBoundingBox().getSize();
        const Ogre::Real largest_dimension = std::max(
          bounds_size.x, std::max(bounds_size.y, bounds_size.z)
        );
        if (largest_dimension <= 0){
            LogManager::getSingleton().logMessage(
              "World-map model '" + mesh_name + "' has empty bounds."
            );
            return;
        }

        // The scale of the model: the size of its largest dimension, or the one that is given.
        const Ogre::Real model_scale = explicit_scale > 0 ? explicit_scale
          : target_size / largest_dimension;
        const Ogre::Vector3 oriented_x = orientation * Ogre::Vector3::UNIT_X;
        const Ogre::Vector3 oriented_y = orientation * Ogre::Vector3::UNIT_Y;
        const Ogre::Vector3 oriented_z = orientation * Ogre::Vector3::UNIT_Z;
        const Ogre::Real world_width =
          Ogre::Math::Abs(oriented_x.x) * bounds_size.x
          + Ogre::Math::Abs(oriented_y.x) * bounds_size.y
          + Ogre::Math::Abs(oriented_z.x) * bounds_size.z;
        const Ogre::Real world_height =
          Ogre::Math::Abs(oriented_x.y) * bounds_size.x
          + Ogre::Math::Abs(oriented_y.y) * bounds_size.y
          + Ogre::Math::Abs(oriented_z.y) * bounds_size.z;
        const Ogre::Real world_depth =
          Ogre::Math::Abs(oriented_x.z) * bounds_size.x
          + Ogre::Math::Abs(oriented_y.z) * bounds_size.y
          + Ogre::Math::Abs(oriented_z.z) * bounds_size.z;
        entity->setRootOrientation(orientation);
        entity->setScale(Ogre::Vector3::UNIT_SCALE * model_scale);
        entity->SetSolid(true);
        entity->SetHeight(world_height * model_scale);
        entity->SetSolidRadius(
          std::max(world_width, world_depth) * model_scale * 0.5f
            * collision_radius_scale
        );
        entity->SetTalkable(talkable);
        if (talkable) entity->SetTalkRadius(entity->GetSolidRadius());
        // The submarine of the overworld is partially under the surface of the water. Only the
        // model is lowered, so its position and collision are the same.
        if (map_id_ == 0 && name == "Submarine"){
            SetModelHeightOffset(entity, -SUBMARINE_SUBMERGED_DEPTH);
        }
        entity->SetCollisionDebugOrientation(
          Ogre::Quaternion(Ogre::Degree(-90), Ogre::Vector3::UNIT_X)
        );
        LogManager::getSingleton().logMessage(
          "Placed world-map model '" + name + "' at "
            + Ogre::StringConverter::toString(surface_position.x) + ", "
            + Ogre::StringConverter::toString(surface_position.z)
        );
    }

    void WorldmapModule::CreateCompanionModels(){
        // These models and their spawn points are now hardcoded, they mmust be
        // loaded according to the story point and save game data.
        const Ogre::Real space = From16BitFixedPoint(8182);
        AddWorldModel(
          "Chocobo", "aja.mesh",
          GetSpawn("Chocobo", Ogre::Vector3(42.5f, 0.0f, 37.5f)),
          space * 0.14f,
          // The animations of the model (asc) already have it the right way up.
          Ogre::Quaternion::IDENTITY, 1.0f, true
        );
        AddWorldModel(
          "Highwind", "cgd.mesh",
          GetSpawn("Highwind", Ogre::Vector3(43.0f, 0.0f, 36.5f)),
          space * 0.25f,
          // The animation of the model (cic) already has it the right way up.
          Ogre::Quaternion::IDENTITY, 0.5f, true
        );
        AddWorldModel(
          "Buggy", "aba.mesh",
          GetSpawn("Buggy", Ogre::Vector3(42.0f, 0.0f, 36.0f)),
          space * 0.3f, Ogre::Quaternion::IDENTITY, 0.5f, true
        );
        AddWorldModel(
          "Submarine", "ddd.mesh",
          GetSpawn("Submarine", Ogre::Vector3(41.5f, 0.0f, 36.5f)),
          space * 0.1125f, Ogre::Quaternion::IDENTITY, 1.0f, true
        );
        AddWorldModel(
          "TinyBronco", "dva.mesh",
          GetSpawn("TinyBronco", Ogre::Vector3(42.0f, 0.0f, 37.37f)),
          space * 0.15f, Ogre::Quaternion::IDENTITY, 0.75f, true
        );
        highwind_entity_ = static_cast<EntityModel*>(
          EntityManager::getSingleton().GetEntity("WorldMapHighwind")
        );
        buggy_entity_ = static_cast<EntityModel*>(
          EntityManager::getSingleton().GetEntity("WorldMapBuggy")
        );
        chocobo_entity_ = static_cast<EntityModel*>(
          EntityManager::getSingleton().GetEntity("WorldMapChocobo")
        );
        submarine_entity_ = static_cast<EntityModel*>(
          EntityManager::getSingleton().GetEntity("WorldMapSubmarine")
        );
        tiny_bronco_entity_ = static_cast<EntityModel*>(
          EntityManager::getSingleton().GetEntity("WorldMapTinyBronco")
        );
        if (chocobo_entity_ != nullptr){
            // The world model of Cloud has the riding animations. They are made for the model of
            // the Chocobo: with the same scale, position and heading, Cloud sits on its back.
            const Ogre::Vector3 size = chocobo_entity_->GetModel()->getBoundingBox().getSize();
            AddWorldModel(
              "ChocoboRider", GetLeaderWorldMesh(), chocobo_entity_->GetPosition(), 1.0f,
              Ogre::Quaternion::IDENTITY, 0.0f, false,
              space * 0.14f / std::max(size.x, std::max(size.y, size.z))
            );
            chocobo_rider_ = static_cast<EntityModel*>(
              EntityManager::getSingleton().GetEntity("WorldMapChocoboRider")
            );
            if (chocobo_rider_ != nullptr){
                chocobo_rider_->SetVisible(false);
                chocobo_rider_->SetSolid(false);
            }
        }
        for (const Ogre::String& name : hidden_vehicles_){
            ::Entity* entity = EntityManager::getSingleton().GetEntity("WorldMap" + name);
            if (entity == nullptr) continue;
            entity->SetVisible(false);
            entity->SetSolid(false);
            entity->SetTalkable(false);
        }
    }

    void WorldmapModule::AddWorldModelFromScript(
      const char* name, const char* hrc, const float x, const float z, const int raw_scale,
      const int direction, const float rotation_x, const float rotation_y, const float rotation_z
    ){
        if (name == nullptr || hrc == nullptr) return;
        // The game scale is for coordinates of 4096 units per world unit, and 0x200 is 1 (15.2).
        // The 1.1 is what the models that were adjusted by looking at them have more.
        const Ogre::Real scale = (static_cast<Ogre::Real>(raw_scale) / 512.0f) * 15.2f / 4096.0f * 1.1f;
        AddWorldModel(
          name, Ogre::String(hrc) + ".mesh", Ogre::Vector3(x, 0.0f, z), 1.0f,
          Ogre::Quaternion::IDENTITY, 1.0f, false, scale
        );
        ::Entity* entity = EntityManager::getSingleton().GetEntity(Ogre::String("WorldMap") + name);
        if (entity == nullptr) return;
        entity->SetSolid(false);
        // The rotation of the model itself.
        entity->setRootOrientation(
          Ogre::Quaternion(Ogre::Degree(rotation_x), Ogre::Vector3::UNIT_X)
            * Ogre::Quaternion(Ogre::Degree(rotation_y), Ogre::Vector3::UNIT_Y)
            * Ogre::Quaternion(Ogre::Degree(rotation_z), Ogre::Vector3::UNIT_Z)
        );
        // The direction of the script is a full turn in 256: 0 faces +Z (south), 64 east (+X), 128 north and
        // 192 west. Checked with the sea around Junon in the scene of the Warship, which sails at 192.
        const Ogre::Radian heading(Ogre::Degree(direction * 360.0f / 256.0f));
        static_cast<EntityModel*>(entity)->GetModel()->getParentSceneNode()->getParentSceneNode()
          ->setOrientation(Ogre::Quaternion(heading, Ogre::Vector3::UNIT_Y));
    }

    void WorldmapModule::SetVehicleHidden(const char* entity_name){
        if (entity_name != nullptr) hidden_vehicles_.insert(entity_name);
    }

    void WorldmapModule::SetSpeed(const char* name, const float speed){
        if (name != nullptr && speed > 0.0f) speeds_[name] = speed;
    }

    void WorldmapModule::SetLowering(const char* name, const float units){
        if (name != nullptr && units >= 0.0f) lowering_[name] = units;
    }

    void WorldmapModule::SetCamera(const char* name, const float distance, const float pitch_degrees){
        if (name != nullptr && distance > 0.0f) camera_settings_[name] = {distance, pitch_degrees};
    }

    float WorldmapModule::GetSpeed(const char* name, const float default_speed) const{
        const auto speed = speeds_.find(name);
        return speed == speeds_.end() ? default_speed : speed->second;
    }

    void WorldmapModule::SetSpawn(const char* entity_name, const float x, const float z){
        if (entity_name == nullptr) return;
        spawn_overrides_[entity_name] = Ogre::Vector2(x, z);
    }

    Ogre::Vector3 WorldmapModule::GetSpawn(
      const Ogre::String& entity_name, const Ogre::Vector3& default_spawn
    ) const{
        const auto spawn = spawn_overrides_.find(entity_name);
        if (spawn == spawn_overrides_.end()) return default_spawn;
        return Ogre::Vector3(spawn->second.x, 0.0f, spawn->second.y);
    }

    void WorldmapModule::UpdateTerrainLowering(EntityModel* model){
        // The submarine of the overworld has its own depth.
        if (model == nullptr || model == submarine_entity_ || model == highwind_entity_) return;
        using WalkType = VGears::WorldmapFileSerializer::TriangleWalkMapTypes;
        Ogre::Vector3 surface;
        uint8 walkability_type = 0;
        float offset = 0.0f;
        if (FindWalkableSurface(model->GetPosition(), surface, false, false, &walkability_type)){
            // Units of the game, which are 1 / 4096 of a world unit each.
            const auto lowering = [this](const char* name){
                const auto found = lowering_.find(name);
                return found == lowering_.end() ? 0.0f : -found->second / 4096.0f;
            };
            if (walkability_type == WalkType::FOREST) offset = lowering("forest");
            else if (walkability_type == WalkType::JUNGLE) offset = lowering("jungle");
            else if (walkability_type == WalkType::SWAMP) offset = lowering("swamp");
            else if (walkability_type == WalkType::RIVER_CROSSING) offset = lowering("river_crossing");
        }
        SetModelHeightOffset(model, offset);
    }

    void WorldmapModule::SetModelOffset(const char* entity_name, const float y){
        if (entity_name == nullptr) return;
        ::Entity* entity = EntityManager::getSingleton().GetEntity(entity_name);
        if (entity == nullptr) return;
        SetModelHeightOffset(static_cast<EntityModel*>(entity), y);
    }

    void WorldmapModule::SetEntityAltitude(const char* entity_name, const float y){
        if (entity_name == nullptr) return;
        ::Entity* entity = EntityManager::getSingleton().GetEntity(entity_name);
        if (entity == nullptr) return;
        const Ogre::Vector3 position = entity->GetPosition();
        entity->SetPosition(Ogre::Vector3(position.x, y, position.z));
    }

    void WorldmapModule::SetModelOrientation(
      const char* entity_name, const float x, const float y, const float z
    ){
        if (entity_name == nullptr) return;
        ::Entity* entity = EntityManager::getSingleton().GetEntity(entity_name);
        if (entity == nullptr) return;
        entity->setRootOrientation(
          Ogre::Quaternion(Ogre::Degree(x), Ogre::Vector3::UNIT_X)
            * Ogre::Quaternion(Ogre::Degree(y), Ogre::Vector3::UNIT_Y)
            * Ogre::Quaternion(Ogre::Degree(z), Ogre::Vector3::UNIT_Z)
        );
    }

    void WorldmapModule::SetModelHeading(const char* entity_name, const float direction){
        if (entity_name == nullptr) return;
        ::Entity* entity = EntityManager::getSingleton().GetEntity(entity_name);
        if (entity == nullptr) return;
        // The same heading as AddWorldModelFromScript.
        const Ogre::Radian heading(Ogre::Degree(direction * 360.0f / 256.0f));
        static_cast<EntityModel*>(entity)->GetModel()->getParentSceneNode()->getParentSceneNode()
          ->setOrientation(Ogre::Quaternion(heading, Ogre::Vector3::UNIT_Y));
        // The flight keeps its own heading, and would turn the vehicle back.
        if (entity == flight_entity_) flight_heading_ = heading.valueRadians();
    }

    void WorldmapModule::MarkScriptedMove(const ::Entity* entity){
        // Only the one that the player controls walks while a script moves it.
        if (entity == EntityManager::getSingleton().ScriptGetPlayerEntity()) scripted_move_timer_ = 0.1f;
    }

    bool WorldmapModule::MoveEntity(const char* entity_name, const float x, const float z){
        if (entity_name == nullptr) return false;
        ::Entity* entity = EntityManager::getSingleton().GetEntity(entity_name);
        if (entity == nullptr) return false;
        const Ogre::Vector3 position = entity->GetPosition();
        const Ogre::Vector3 target = position + Ogre::Vector3(x, 0.0f, z);
        // The ones at a height of the world don't follow the ground.
        if (absolute_height_entities_.count(entity_name) != 0){
            entity->SetPosition(target);
            MarkScriptedMove(entity);
            return true;
        }
        Ogre::Vector3 surface;
        if (!FindWalkableSurface(target, surface, false, false)) return false;
        Ogre::Vector3 current_surface;
        if (FindWalkableSurface(position, current_surface, false, false)){
            surface.y += position.y - current_surface.y;
        }
        entity->SetPosition(surface);
        MarkScriptedMove(entity);
        return true;
    }

    void WorldmapModule::SetTerrainProgress(const int progress){terrain_progress_ = progress;}

    void WorldmapModule::PlaceSnowPole(){
        if (player_entity_ == nullptr) return;
        const Ogre::Vector3 position = player_entity_->GetPosition();
        PlaceSnowPoleAt(position.x, position.z);
    }

    void WorldmapModule::PlaceSnowPoleAt(const float x, const float z){
        snow_.PlacePole([this, x, z](const std::string& name){
            // The model and scale of the snow poles of the game (WorldMapModels: djc, 0x300).
            AddWorldModelFromScript(name.c_str(), "djc", x, z, 0x300, 0, 0.0f, 0.0f, 0.0f);
        });
    }

    std::string WorldmapModule::GetSnowPoleName(const int index) const{return snow_.GetPoleName(index);}

    float WorldmapModule::GetCameraYaw() const{return camera_yaw_;}

    void WorldmapModule::SetCameraYaw(const float yaw){
        // The script puts the camera there at once (ff7.exe 0x743479).
        camera_yaw_ = yaw;
        camera_yaw_drawn_ = yaw;
    }

    int WorldmapModule::GetCameraView() const{return camera_view_;}

    void WorldmapModule::SetCameraView(const int view){
        camera_view_ = view & 3;
        // The views that look north have the target on it at once, and the camera that is drawn turns back to it. The
        // snow map keeps turning by itself (ff7.exe 0x7435a7).
        if (camera_view_ < 2 && map_id_ != 2) camera_yaw_ = 0.0f;
    }

} // namespace VGears
