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

#include <map>
#include <string>
#include <utility>
#include <vector>
#include <OgreMaterial.h>
#include "installer/effects/SnowboardObjects.h"
#include "installer/effects/SnowboardRider.h"
#include "installer/extractors/WorldArchive.h"
#include "installer/formats/SnowboardExe.h"
#include "installer/formats/TmdFile.h"

/**
 * Converts the data of the snowboard minigame (data/minigame/snowboard-us.lgp) to game/minigame/snowboard.
 *
 * Each object of its two TMD files, the one of the story (for_ev) and the one of the Gold Saucer (for_gs), is
 * written as a mesh, snowboard_ev_NUMBER.mesh and snowboard_gs_NUMBER.mesh, with the coordinates of the file and y
 * and z turned to the ones of the engine. The textures are written as snowboard_NAME.png, and the materials of
 * all the meshes to snowboard.material: snowboard/colour for the polygons with colours, and snowboard/NAME for the
 * ones with a texture. The courses are written to snowboard.lua (see SnowboardExe::ToLua).
 */
class SnowboardInstaller{

    public:

        /**
         * @param[in] data_dir Folder of the game data (game/), with a slash at the end.
         */
        explicit SnowboardInstaller(const std::string& data_dir);

        /**
         * Converts the data. Errors are written to the log.
         *
         * @param[in] archive The archive of the minigame.
         * @param[in] exe What the minigame takes from ff7.exe.
         * @param[in] riders The riders posed by ff7.exe, or none if they couldn't be read.
         * @param[in] objects The objects of the courses made by ff7.exe, or none if they couldn't be read.
         */
        void Install(
          WorldArchive& archive, const SnowboardExe::Tables& exe, const std::vector<SnowboardRider::Rider>& riders,
          const SnowboardObjects::Objects* objects
        );

    private:

        /** Writes the textures, and keeps their sizes. */
        void ConvertTextures(WorldArchive& archive);

        /** Writes each object of a TMD file as a mesh. */
        void ConvertModels(const TmdFile& tmd, const std::string& prefix);

        /** Creates the materials, one for the colours and one for each texture. */
        void CreateMaterials();

        /** Writes the materials, and removes them. */
        void WriteMaterials();

        std::string OutputDir() const;

        std::string data_dir_;
        SnowboardExe::Tables exe_;
        /** The size of each texture, by its name. */
        std::map<std::string, std::pair<int, int>> sizes_;
        std::vector<Ogre::MaterialPtr> materials_;
        /** Triangles without a texture found, for the log. */
        int untextured_ = 0;
};
