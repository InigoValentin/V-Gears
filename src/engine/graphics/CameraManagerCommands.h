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

#include <OgreStringConverter.h>
#include "CameraManager.h"
#include "engine/config/ConfigCmdHandler.h"
#include "engine/ui/Console.h"

void CommandCameraFree(const Ogre::StringVector& params){
    if (params.size() < 2){
        Console::getSingleton().AddTextToOutput("Usage: /camera_free <enable>");
        return;
    }
    const bool enable = Ogre::StringConverter::parseBool(params[1]);
    CameraManager::getSingleton().SetCameraFree(enable);
    if (enable){
        Console::getSingleton().AddTextToOutput("Free camera on:");
        Console::getSingleton().AddTextToOutput("  Shift + walk controls: move");
        Console::getSingleton().AddTextToOutput("  Shift + L1 / R1: turn around the player");
        Console::getSingleton().AddTextToOutput("  Hold the right mouse button and move the mouse: turn");
        Console::getSingleton().AddTextToOutput("  set camera_speed <value>: speed");
        Console::getSingleton().AddTextToOutput("  camera_free false: put the view back");
    }
}

void CommandCameraFreeCompletition( Ogre::StringVector& complete_params ){
    complete_params.push_back( "true" );
    complete_params.push_back( "false" );
}

void CameraManager::InitCommands(){
    ConfigCmdHandler::getSingleton().AddCommand(
      "camera_free", "Enable or disable free camera", "",
      CommandCameraFree, CommandCameraFreeCompletition
    );
}
