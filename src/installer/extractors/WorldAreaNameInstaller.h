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
 * Writes the names of the areas of the world map (world/scripts/world_area_names.lua), which the main
 * menu and the save slots show. They are the first messages of the "mes" file of the world map archive,
 * in the order of the region of the terrain triangles.
 */
class WorldAreaNameInstaller{

    public:

        /**
         * Constructor.
         *
         * @param[in] data_dir The game data folder.
         */
        explicit WorldAreaNameInstaller(const std::string& data_dir);

        /**
         * Writes the names.
         *
         * @param[in] messages The contents of the "mes" file.
         */
        void Install(const std::vector<u8>& messages);

        /**
         * Reads the names of the areas.
         *
         * @param[in] messages The contents of the "mes" file: the number of messages, the offset of
         * each one (16 bits each) and the messages, which end with 0xFF.
         * @return The names, by region. Empty if the data is not valid.
         */
        static std::vector<std::string> ReadNames(const std::vector<u8>& messages);

        /**
         * Number of areas.
         */
        static const size_t AREA_COUNT;

    private:

        /**
         * The game data folder.
         */
        std::string data_dir_;
};
