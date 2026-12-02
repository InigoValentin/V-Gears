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
#include <cmath>
#include <OgreEntity.h>
#include <OgreSceneNode.h>
#include "engine/entity/EntityManager.h"
#include "engine/entity/EntityModel.h"

namespace VGears {

    /// Bits of the flags of the state of an entity.
    static const int STATE_VISIBLE = 1;
    static const int STATE_SOLID = 2;
    static const int STATE_TALKABLE = 4;

    /**
     * Converts the orientation of a model to a direction of the game.
     *
     * @param[in] orientation The orientation.
     * @return The direction, 0 to 255 for a full turn, 0 facing +Z.
     */
    static int ToDirection(const Ogre::Quaternion& orientation){
        const Ogre::Vector3 forward = orientation * Ogre::Vector3::UNIT_Z;
        const float turns = std::atan2(forward.x, forward.z) / Ogre::Math::TWO_PI;
        return static_cast<int>(std::floor(turns * 256.0f + 0.5f)) & 255;
    }

    /**
     * Converts a direction of the game to the orientation of a model.
     *
     * @param[in] direction The direction, 0 to 255 for a full turn.
     * @return The orientation.
     */
    static Ogre::Quaternion ToOrientation(const int direction){
        return Ogre::Quaternion(
          Ogre::Radian(Ogre::Degree(direction * 360.0f / 256.0f)), Ogre::Vector3::UNIT_Y
        );
    }

    bool WorldmapModule::IsActive() const{return initialized_ && frame_listener_attached_;}

    int WorldmapModule::GetMapId() const{return map_id_;}

    int WorldmapModule::GetRegion() const{
        const ::Entity* active = EntityManager::getSingleton().ScriptGetPlayerEntity();
        if (!IsActive() || active == nullptr) return -1;
        Ogre::Vector3 surface;
        size_t triangle_index = 0;
        if (!FindWalkableSurface(active->GetPosition(), surface, false, false, nullptr, &triangle_index)){
            return -1;
        }
        return terrain_.GetTriangles()[triangle_index].region;
    }

    bool WorldmapModule::IsEventPaused() const{
        return paused_for_battle_ || EntityManager::getSingleton().IsPaused();
    }

    bool WorldmapModule::CanSave() const{
        if (!IsActive() || paused_for_battle_ || transition_stage_ != TransitionStage::NONE) return false;
        const ::Entity* active = EntityManager::getSingleton().ScriptGetPlayerEntity();
        if (active == nullptr) return false;
        // The entity of a scripted scene is none of these.
        return active == player_entity_ || active == chocobo_entity_ || active == buggy_entity_
          || active == highwind_entity_ || active == submarine_entity_ || active == tiny_bronco_entity_;
    }

    int WorldmapModule::GetModelHeading(const char* entity_name){
        return std::get<4>(GetEntityState(entity_name, false));
    }

    std::tuple<bool, float, float, float, int, int> WorldmapModule::GetEntityState(
      const char* entity_name, const bool overworld
    ) const{
        const auto not_found = std::make_tuple(false, 0.0f, 0.0f, 0.0f, 0, 0);
        if (entity_name == nullptr) return not_found;
        EntityState state;
        if (overworld){
            bool found = false;
            for (const EntityState& saved : overworld_snapshot_){
                if (saved.name != entity_name) continue;
                state = saved;
                found = true;
            }
            if (!found) return not_found;
        }
        else{
            EntityModel* entity = dynamic_cast<EntityModel*>(
              EntityManager::getSingleton().GetEntity(entity_name)
            );
            if (entity == nullptr) return not_found;
            // As it is in the map, not as it is seen from the other side of an edge.
            state.position = terrain_.Wrap(entity->GetPosition());
            state.orientation = entity->GetModel()->getParentSceneNode()->getParentSceneNode()
              ->getOrientation();
            state.visible = entity->IsVisible();
            state.solid = entity->IsSolid();
            state.talkable = entity->IsTalkable();
        }
        const int flags = (state.visible ? STATE_VISIBLE : 0) | (state.solid ? STATE_SOLID : 0)
          | (state.talkable ? STATE_TALKABLE : 0);
        return std::make_tuple(
          true, state.position.x, state.position.y, state.position.z, ToDirection(state.orientation), flags
        );
    }

    void WorldmapModule::SetEntityState(
      const char* entity_name, const bool overworld, const float x, const float y, const float z,
      const int direction, const int flags
    ){
        if (entity_name == nullptr) return;
        EntityState state;
        state.name = entity_name;
        state.position = Ogre::Vector3(x, y, z);
        state.orientation = ToOrientation(direction);
        state.visible = (flags & STATE_VISIBLE) != 0;
        state.solid = (flags & STATE_SOLID) != 0;
        state.talkable = (flags & STATE_TALKABLE) != 0;
        if (overworld){
            // Restored when the overworld is loaded again (see RestoreOverworldSnapshot).
            for (EntityState& saved : overworld_snapshot_){
                if (saved.name != state.name) continue;
                saved = state;
                return;
            }
            overworld_snapshot_.push_back(state);
            return;
        }
        EntityModel* entity = dynamic_cast<EntityModel*>(
          EntityManager::getSingleton().GetEntity(entity_name)
        );
        if (entity == nullptr) return;
        entity->SetPosition(state.position);
        entity->GetModel()->getParentSceneNode()->getParentSceneNode()->setOrientation(state.orientation);
        entity->SetVisible(state.visible);
        entity->SetSolid(state.solid);
        entity->SetTalkable(state.talkable);
    }

    void WorldmapModule::ClearOverworldState(){overworld_snapshot_.clear();}

    void WorldmapModule::SnapCamera(){
        if (IsActive()) UpdateCamera(0, true);
    }

} // namespace VGears
