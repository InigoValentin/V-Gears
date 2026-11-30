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

#include <string>
#include <vector>
#include "common/TypeDefine.h"

/**
 * Writes the texts of the world map (world/texts.xml), which the windows of its scripts show. They are
 * the messages of the "mes" file of the world map archive, named "world_<number>".
 */
class WorldTextInstaller{

    public:

        /**
         * Constructor.
         *
         * @param[in] data_dir The game data folder.
         */
        explicit WorldTextInstaller(const std::string& data_dir);

        /**
         * Writes the texts.
         *
         * @param[in] messages The contents of the "mes" file.
         */
        void Install(const std::vector<u8>& messages);

    private:

        /**
         * The game data folder.
         */
        std::string data_dir_;
};
