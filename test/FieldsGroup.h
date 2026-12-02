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

#pragma once

#include <OgreResourceGroupManager.h>
#include <string>
#include <vector>
#include "GameFolder.h"
#include "formats/field/LZSFLevelFileManager.h"
#include "formats/field/MapListFile.h"

/**
 * The resource group "FFVIIFields" of the installers, with the archive of the fields of a game as its location. The group is
 * kept for the whole program (what it loaded is not unloaded), so the archive of the game of each test replaces the last
 * one. It is shared by all the tests: each one with its own idea of what the last archive was would leave the others' in it.
 */
namespace FieldsGroup{

    /** Replaces the archive of the group with the one of the game, and forgets what was loaded from the last. */
    inline void Use(GameFolder& game, const std::vector<std::string>& names){
        Ogre::ResourceGroupManager& groups = Ogre::ResourceGroupManager::getSingleton();
        static std::string previous;
        if (!groups.resourceGroupExists("FFVIIFields")) groups.createResourceGroup("FFVIIFields");
        if (!previous.empty() && groups.resourceLocationExists(previous, "FFVIIFields")) groups.removeResourceLocation(previous, "FFVIIFields");
        previous = (game.Game() / "data" / "field" / "flevel.lgp").string();
        groups.addResourceLocation(previous, "LGP", "FFVIIFields");
        // The list of maps and the fields that an earlier test loaded with the same names are not the ones of this archive.
        for (const std::string& name : names){
            if (name == "maplist"){
                if (VGears::MapListFileManager::getSingletonPtr() != nullptr && VGears::MapListFileManager::getSingleton().resourceExists(name, "FFVIIFields"))
                    VGears::MapListFileManager::getSingleton().remove(name, "FFVIIFields");
            }
            else if (VGears::LZSFLevelFileManager::getSingletonPtr() != nullptr && VGears::LZSFLevelFileManager::getSingleton().resourceExists(name, "FFVIIFields"))
                VGears::LZSFLevelFileManager::getSingleton().remove(name, "FFVIIFields");
        }
    }

}
