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

#include "modules/worldmap/WorldmapBinds.h"
#include "engine/script/LuaIncludes.h"
#include "modules/worldmap/WorldmapModule.h"

namespace VGears{

    void BindWorldmapModule(lua_State* state){
        sol::state_view lua_view(state);
        sol::table lua = lua_view.globals();

        lua.new_usertype<WorldmapModule>(
          "world_map_module",
          "init", sol::overload(
            [](WorldmapModule& module){module.Init(0);},
            [](WorldmapModule& module, const int map_id){module.Init(map_id);}
          ),
          "suspend", &WorldmapModule::Suspend,
          "clear_vehicle_terrains", &WorldmapModule::ClearVehicleTerrains,
          "add_vehicle_terrain", &WorldmapModule::AddVehicleTerrain,
          "get_terrain_type_under_entity", &WorldmapModule::GetTerrainTypeUnderEntity,
          "get_terrain_triangle_under_entity", &WorldmapModule::GetTerrainTriangleUnderEntity,
          "unboard_vehicle", &WorldmapModule::UnboardVehicle,
          "set_encounters_locked", &WorldmapModule::SetEncountersLocked,
          "set_model_orientation", &WorldmapModule::SetModelOrientation,
          "set_model_heading", &WorldmapModule::SetModelHeading,
          "get_model_heading", &WorldmapModule::GetModelHeading,
          "get_triangle_function_under_entity", &WorldmapModule::GetTriangleFunctionUnderEntity,
          "move_entity", &WorldmapModule::MoveEntity,
          "get_camera_yaw", &WorldmapModule::GetCameraYaw,
          "set_camera_yaw", &WorldmapModule::SetCameraYaw,
          "get_snow_pole_name", &WorldmapModule::GetSnowPoleName,
          "place_snow_pole", &WorldmapModule::PlaceSnowPoleAt,
          "set_terrain_progress", &WorldmapModule::SetTerrainProgress,
          "is_event_paused", &WorldmapModule::IsEventPaused,
          "set_model_offset", &WorldmapModule::SetModelOffset,
          "set_entity_altitude", &WorldmapModule::SetEntityAltitude,
          "enter", &WorldmapModule::Enter,
          "set_spawn", &WorldmapModule::SetSpawn,
          "set_speed", &WorldmapModule::SetSpeed,
          "set_camera", &WorldmapModule::SetCamera,
          "set_vehicle_hidden", &WorldmapModule::SetVehicleHidden,
          "add_world_model", &WorldmapModule::AddWorldModelFromScript,
          "is_active", &WorldmapModule::IsActive,
          "get_map_id", &WorldmapModule::GetMapId,
          "get_region", &WorldmapModule::GetRegion,
          "can_save", &WorldmapModule::CanSave,
          "get_entity_state", &WorldmapModule::GetEntityState,
          "set_entity_state", &WorldmapModule::SetEntityState,
          "clear_overworld_state", &WorldmapModule::ClearOverworldState,
          "snap_camera", &WorldmapModule::SnapCamera
        );
        lua["world_map_module"] = WorldmapModule::getSingletonPtr();
    }
}
