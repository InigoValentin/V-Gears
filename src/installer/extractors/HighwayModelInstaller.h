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

#include <set>
#include <string>
#include "WorldModelInstaller.h"
#include "installer/formats/HighwayData.h"
#include "installer/effects/HighwayHud.h"
#include "installer/formats/HighwayExe.h"

/**
 * Converts the models, the scenery and the road textures of the motorbike chase (data/minigame/high-us.lgp)
 * to game/minigame/highway, and writes what the engine needs of the data and of ff7.exe to game/minigame/highway/highway.lua.
 */
class HighwayModelInstaller: public WorldModelInstaller{

    public:

        using WorldModelInstaller::WorldModelInstaller;

        /**
         * Converts the data of the chase.
         *
         * Errors are written to the log.
         *
         * @param[in] archive The archive of the minigame.
         * @param[in] exe What the chase takes from ff7.exe.
         * @param[in] hud The pictures that ff7.exe draws over the chase, null if they couldn't be recorded.
         */
        void Install(WorldArchive& archive, const HighwayExe::Tables& exe, const HighwayHud::Hud* hud);

    protected:

        bool IsModel(const std::string& file_name) const override;
        std::string OutputPrefix() const override{return "highway_";}
        std::string TempDir() const override;
        std::string ModelsDir() const override;
        void AddAnimations(const std::string& model_name, Ogre::SkeletonPtr& skeleton) const override;
        /** The scenery doesn't move, so it is written without skeleton. */
        void PrepareMesh(const Ogre::MeshPtr& mesh) const override;

    private:

        /** Converts the pieces of scenery that the road uses, as highway_piece_NAME.mesh. */
        void ConvertPieces(const HighwayData::Data& data);

        /** Converts the textures of the road, as highway_road_NAME.png. */
        void ConvertRoadTextures();

        /**
         * Converts the textures of the pictures drawn over the chase to game/ui/images/highway.
         *
         * @return The Lua table of the pictures.
         */
        std::string ConvertHud(const HighwayHud::Hud& hud);

        HighwayExe::Tables exe_;
        /** True while the scenery is being converted. */
        bool static_mesh_ = false;
};
