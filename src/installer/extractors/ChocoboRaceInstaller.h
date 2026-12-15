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
#include "installer/extractors/WorldArchive.h"
#include "installer/formats/ChocoboTrack.h"

/**
 * Converts the data of the chocobo race (data/minigame/chocobo.lgp) to game/minigame/chocobo.
 *
 * Each track (long and short) is written as a mesh with the colours of its polygons, chocobo_long.mesh and
 * chocobo_short.mesh, and its sky as chocobo_long_sky.mesh and chocobo_short_sky.mesh, with the coordinates of the
 * file and y and z turned to the ones of the engine. The material of all of them is chocobo.material, with the
 * material chocobo/colour. The guides of the tracks (the left and right side at each place) are written to
 * chocobo.lua.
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
         */
        void Install(WorldArchive& archive);

        /**
         * The text of chocobo.lua for some tracks.
         *
         * @param[in] tracks The long track and the short one.
         */
        static std::string ToLua(const std::array<ChocoboTrack::Track, 2>& tracks);

    private:

        /** Writes a mesh with some polygons. */
        void WriteMesh(const std::vector<ChocoboTrack::Polygon>& polygons, const std::string& name) const;

        std::string OutputDir() const;

        std::string data_dir_;
};
