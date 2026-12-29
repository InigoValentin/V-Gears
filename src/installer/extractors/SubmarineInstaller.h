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
#include "installer/extractors/WorldArchive.h"
#include "installer/effects/SubmarineHud.h"
#include "installer/formats/SubmarineExe.h"

/**
 * Converts the data of the submarine minigame (data/minigame/sub.lgp and ff7.exe) to game/minigame/submarine.
 *
 * The textures of the archive, which have the panels, the gauges and the font of the minigame, are written as
 * submarine_NAME.png in ui/images/submarine (the interface draws them). The tables of ff7.exe are written to submarine.lua (see SubmarineExe::ToLua).
 */
class SubmarineInstaller{

    public:

        /**
         * @param[in] data_dir Folder of the game data (game/), with a slash at the end.
         */
        explicit SubmarineInstaller(const std::string& data_dir);

        /**
         * Converts the data. Errors are written to the log.
         *
         * @param[in] archive The archive of the minigame.
         * @param[in] exe What the minigame takes from ff7.exe.
         * @param[in] hud The pictures that ff7.exe draws over the minigame; none if they could not be read.
         */
        void Install(WorldArchive& archive, const SubmarineExe::Tables& exe, const std::vector<SubmarineHud::Piece>& hud = {});

    private:

        std::string OutputDir() const;
        std::string ImageDir() const;

        std::string data_dir_;
};
