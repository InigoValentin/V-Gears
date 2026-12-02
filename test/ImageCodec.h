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

#include <boost/filesystem.hpp>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <OgreRoot.h>
#include "common/OgrePlugins.h"

/**
 * Loads the plugin of Ogre that reads and writes PNG and JPEG images, which the tests don't have until they ask for it
 * (the engine gets it from its plugins file).
 */
namespace ImageCodec{

    /** Looks for the plugin and loads it. */
    inline bool TryLoad(){
        try{
            const std::vector<boost::filesystem::path> directories = VGears::OgrePlugins::SearchDirectories(
              boost::filesystem::current_path(), "", boost::filesystem::current_path(), "");
            const std::string version = std::to_string(OGRE_VERSION_MAJOR) + "." + std::to_string(OGRE_VERSION_MINOR) + "."
              + std::to_string(OGRE_VERSION_PATCH);
            const boost::filesystem::path plugin = VGears::OgrePlugins::Find("Codec_STBI", directories, version);
            if (plugin.empty()) throw std::runtime_error("not found");
            Ogre::Root::getSingleton().loadPlugin(plugin.string());
            return true;
        }
        catch (const std::exception&){return false;}
    }

    /**
     * Loads the codec once.
     *
     * @return False if the plugin is not on this machine, in which case a test that needs it has nothing to check. With the
     *         environment variable VGEARS_REQUIRE_IMAGE_CODEC set (the CI does), a missing plugin is an error instead, so
     *         the tests that write images can't be skipped without anybody noticing.
     */
    inline bool Load(){
        static int state = 0;      // 0: not tried, 1: loaded, -1: not available.
        if (state == 0) state = TryLoad() ? 1 : -1;
        if (state < 0 && std::getenv("VGEARS_REQUIRE_IMAGE_CODEC") != nullptr)
            throw std::runtime_error("The Ogre plugin Codec_STBI is not available, and VGEARS_REQUIRE_IMAGE_CODEC is set");
        return state > 0;
    }

}
