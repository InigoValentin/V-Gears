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

#pragma once

#include <string>
#include <vector>
#include <OgreMaterial.h>
#include "installer/effects/ChocoboHud.h"
#include "installer/extractors/WorldArchive.h"
#include "installer/formats/ChocoboExe.h"
#include "installer/formats/ChocoboTrack.h"

/**
 * Converts the data of the chocobo race (data/minigame/chocobo.lgp) to game/minigame/chocobo.
 *
 * Each track (long and short) is written as a mesh with the colours of its polygons, chocobo_long.mesh and
 * chocobo_short.mesh, and its sky as chocobo_long_sky.mesh and chocobo_short_sky.mesh, with the coordinates of the
 * file and y and z turned to the ones of the engine. The material of all of them is chocobo.material, with the
 * material chocobo/colour. The guides of the tracks (the left and right side at each place) are written to
 * chocobo.lua, with the lanes of each guide, the stats of the computer racers and the numbers that the race takes from
 * ff7.exe.
 */
class ChocoboRaceInstaller{

    public:

        /**
         * @param[in] data_dir Folder of the game data (game/), with a slash at the end.
         */
        explicit ChocoboRaceInstaller(const std::string& data_dir);

        /**
         * Converts the data. Errors are written to the log.
         *
         * @param[in] archive The archive of the minigame.
         * @param[in] exe What the race takes from ff7.exe; if it is not valid, the race has no numbers.
         * @param[in] huds The pictures drawn over the race for each class of race, or null if they couldn't be recorded.
         */
        void Install(WorldArchive& archive, const ChocoboExe::Tables& exe, const std::vector<ChocoboHud::Hud>* huds);

        /**
         * The text of chocobo.lua for some tracks.
         *
         * @param[in] tracks The long track and the short one.
         * @param[in] exe What the race takes from ff7.exe.
         */
        static std::string ToLua(const std::array<ChocoboTrack::Track, 2>& tracks, const ChocoboExe::Tables& exe);

    private:

        /** Saves the textures of the pictures over the race (of all the classes) and returns the text of their tables. */
        std::string ConvertHuds(WorldArchive& archive, const std::vector<ChocoboHud::Hud>& huds) const;

        /**
         * Converts the images of the scenery to PNG files (chocobo_scenery_NAME.png).
         *
         * @return The materials of the images, chocobo/scenery/NAME.
         */
        std::vector<Ogre::MaterialPtr> ConvertScenery(WorldArchive& archive, const ChocoboExe::Tables& exe) const;

        /** Writes a mesh with some polygons. */
        void WriteMesh(const std::vector<ChocoboTrack::Polygon>& polygons, const std::string& name) const;

        std::string OutputDir() const;

        std::string data_dir_;
};
