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

#include <memory>
#include <string>
#include <tinyxml.h>
#include "installer/tables/ExeSections.h"

/**
 * Writes the tables of the particles of the world map (world/particles.xml), which are in ff7.exe: the
 * splashes and trails of the entities and the wake of the Midgar Zolom use them.
 */
class WorldParticleInstaller{

    public:

        /**
         * Constructor.
         *
         * @param[in] data_dir The game data folder.
         */
        explicit WorldParticleInstaller(const std::string& data_dir);

        /**
         * Writes the tables. Without them the world map has no particles.
         *
         * @param[in] exe_path Path to ff7.exe.
         */
        void Install(const std::string& exe_path);

        /**
         * Creates the element with the tables: the types of particle (the first frame of each one, and if
         * it lies on the ground), and the frames (duration and flags, mode, half sizes, the corners in the
         * sheet and the palette).
         *
         * @param[in] image The executable.
         * @return The element, or null if the executable doesn't have the tables.
         */
        static std::unique_ptr<TiXmlElement> CreateParticles(const ExeSections::Image& image);

    private:

        /**
         * The game data folder.
         */
        std::string data_dir_;
};
