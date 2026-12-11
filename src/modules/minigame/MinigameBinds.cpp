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

#include "modules/minigame/MinigameBinds.h"
#include "engine/script/LuaIncludes.h"
#include "modules/minigame/HighwayModule.h"

namespace VGears{

    void BindMinigameModule(lua_State* state){
        sol::state_view lua(state);
        lua.new_usertype<HighwayModule>(
          "highway_module_type",
          "clear", &HighwayModule::Clear,
          "set_rule", &HighwayModule::SetRule,
          "add_model", &HighwayModule::AddModel,
          "add_animation", &HighwayModule::AddAnimation,
          "set_name", &HighwayModule::SetName,
          "add_stretch", &HighwayModule::AddStretch,
          "add_surface", &HighwayModule::AddSurface,
          "add_surface_tile", &HighwayModule::AddSurfaceTile,
          "add_piece", &HighwayModule::AddPiece,
          "add_switch", &HighwayModule::AddSwitch,
          "set_piece_name", &HighwayModule::SetPieceName,
          "add_asphalt", &HighwayModule::AddAsphalt,
          "add_barrier", &HighwayModule::AddBarrier,
          "set_background", &HighwayModule::SetBackground,
          "set_scales", &HighwayModule::SetScales,
          "add_path", &HighwayModule::AddPath,
          "add_path_frame", &HighwayModule::AddPathFrame,
          "add_camera_event", &HighwayModule::AddCameraEvent,
          "set_camera_fov", &HighwayModule::SetCameraFov,
          "set_ending", &HighwayModule::SetEnding,
          "start", &HighwayModule::Start,
          "stop", &HighwayModule::Stop,
          "is_finished", &HighwayModule::IsFinished,
          "get_score", &HighwayModule::GetScore,
          "get_health", &HighwayModule::GetHealth,
          "get_frame", &HighwayModule::GetFrame
        );
        lua["highway_module"] = HighwayModule::getSingletonPtr();
    }
}
