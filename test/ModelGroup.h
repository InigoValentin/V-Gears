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

#include <OgreMeshManager.h>
#include <OgreResourceGroupManager.h>
#include <OgreSkeletonManager.h>
#include <string>
#include <vector>
#include "InstallerManagers.h"
#include "formats/model/AFileManager.h"
#include "formats/model/HRCFileManager.h"
#include "formats/model/PFileManager.h"
#include "formats/model/RSDFileManager.h"

/**
 * The resource group where the installers of the models find the files that they write to the temporary folder, empty for each
 * test: what an earlier test loaded from its folders (which are gone) would be used instead of the files of this one, because the
 * resources are kept by name and the locations are indexed when they are added.
 */
namespace ModelGroup{

    // Removes the resources of the group of the models that a manager has.
    inline void Clear(Ogre::ResourceManager& manager){
        std::vector<Ogre::ResourceHandle> handles;
        Ogre::ResourceManager::ResourceMapIterator resources = manager.getResourceIterator();
        while (resources.hasMoreElements()){
            const Ogre::ResourcePtr resource = resources.getNext();
            if (resource->getGroup() == "FFVII") handles.push_back(resource->getHandle());
        }
        for (const Ogre::ResourceHandle handle : handles){
            if (!manager.getByHandle(handle).isNull()) manager.remove(handle);
        }
    }

    inline void Reset(){
        InstallerManagers::Install();
        Ogre::ResourceGroupManager& groups = Ogre::ResourceGroupManager::getSingleton();
        if (!groups.resourceGroupExists("FFVII")) groups.createResourceGroup("FFVII");
        // The list changes while the locations are removed: the names are copied first.
        std::vector<std::string> locations;
        for (const Ogre::ResourceGroupManager::ResourceLocation& location : groups.getResourceLocationList("FFVII"))
            locations.push_back(location.archive->getName());
        for (const std::string& location : locations) groups.removeResourceLocation(location, "FFVII");
        // Only the resources of the group of the models: the meshes of the other tests of the program are in other groups.
        Clear(VGears::HRCFileManager::GetSingleton());
        Clear(VGears::RSDFileManager::GetSingleton());
        Clear(VGears::PFileManager::GetSingleton());
        Clear(VGears::AFileManager::GetSingleton());
        Clear(Ogre::MeshManager::getSingleton());
        Clear(Ogre::SkeletonManager::getSingleton());
        if (!groups.resourceGroupExists("FFVIITextures")) groups.createResourceGroup("FFVIITextures");
    }

}
