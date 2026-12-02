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

#include <OgreLogManager.h>
#include <memory>

namespace TestLog{

    /**
     * Makes sure there is an Ogre log manager, which the logging macros of the code under test need.
     *
     * It writes no log file. Call it at the start of any test that can log. It lives until the end of the program.
     */
    inline void Ensure(){
        static std::unique_ptr<Ogre::LogManager> manager;
        if (Ogre::LogManager::getSingletonPtr() == nullptr){
            manager = std::make_unique<Ogre::LogManager>();
            manager->createLog("test.log", true, false, true);
        }
    }

}
