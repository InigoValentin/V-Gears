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

#include <memory>
#include <vector>
#include <OgreArchiveManager.h>
#include <OgreResourceManager.h>
#include "EngineHost.h"
#include "formats/field/Background2DFileManager.h"
#include "formats/field/BackgroundFileManager.h"
#include "formats/field/CameraMatrixFileManager.h"
#include "formats/field/LZSFLevelFileManager.h"
#include "formats/field/MapListFile.h"
#include "formats/field/PaletteFileManager.h"
#include "formats/field/TriggersFile.h"
#include "formats/field/WalkmeshFileManager.h"
#include "formats/lgp/LGPArchiveFactory.h"
#include "formats/model/AFileManager.h"
#include "formats/model/FF7ModelListFileManager.h"
#include "formats/model/HRCFileManager.h"
#include "formats/model/PFileManager.h"
#include "formats/model/RSDFileManager.h"
#include "formats/texture/TexCodec.h"

/**
 * The resource managers of the formats of the game and the archive factory of the LGP files, which the program makes when it
 * starts and the installers of the models and the fields use. They are made once and live until the end of the program.
 */
namespace InstallerManagers{

    // Makes a manager unless the program has one already (a test of a format can have made it).
    template<typename Manager> void Add(std::vector<std::shared_ptr<Ogre::ResourceManager>>& managers){
        try{
            managers.emplace_back(std::make_shared<Manager>());
        }
        catch (const std::exception&){}
    }

    inline void Install(){
        static bool done = false;
        if (done) return;
        done = true;
        EngineHost::Get();
        Ogre::ArchiveManager::getSingleton().addArchiveFactory(new VGears::LGPArchiveFactory());
        VGears::TexCodec::install();
        VGears::TexCodec::initialise();
        // Never destroyed: Ogre has gone when the program ends, and a manager asks its group manager about its resources.
        static auto& managers = *new std::vector<std::shared_ptr<Ogre::ResourceManager>>();
        Add<VGears::CameraMatrixFileManager>(managers);
        Add<VGears::PaletteFileManager>(managers);
        Add<VGears::WalkmeshFileManager>(managers);
        Add<VGears::ModelListFileManager>(managers);
        Add<VGears::HRCFileManager>(managers);
        Add<VGears::RSDFileManager>(managers);
        Add<VGears::AFileManager>(managers);
        Add<VGears::PFileManager>(managers);
        Add<VGears::LZSFLevelFileManager>(managers);
        Add<VGears::BackgroundFileManager>(managers);
        Add<VGears::Background2DFileManager>(managers);
        Add<VGears::TriggersFileManager>(managers);
        Add<VGears::MapListFileManager>(managers);
    }

}
