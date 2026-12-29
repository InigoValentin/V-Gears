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
#include "installer/formats/ArenaData.h"

/**
 * Writes the data of the reels of the arena (see ArenaData): the table to game/battle/arena.lua and the pictures of
 * the symbols to ui/images/arena/symbol_NN.png.
 */
class ArenaInstaller{

    public:

        /**
         * @param[in] data_dir Folder of the game data (game/), with a slash at the end.
         */
        explicit ArenaInstaller(const std::string& data_dir);

        /**
         * Writes the data. Errors are written to the log.
         *
         * @param[in] data What was read from ff7.exe and CO.BIN.
         */
        void Install(const ArenaData::Data& data);

    private:

        std::string data_dir_;
};
