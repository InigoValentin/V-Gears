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
#include <cstdint>

/**
 * Converts the tutorials of the menus (the *.tut files of flevel.lgp, played by the TUTOR opcode)
 * to Lua.
 *
 * A file is a table of word offsets (the first one tells how many there are) to the byte code of
 * each tutorial: the commands wait (0x00), press a button of the pad (0x02-0x0D), text (0x10), end
 * (0x11) and place the window (0x12). The output is a Lua table with a list of steps per
 * tutorial, the ones that data/engine/scripts/menu/tutorial.lua plays.
 */
class TutorialConverter{

    public:

        /**
         * Converts a file of tutorials.
         *
         * @param[in] data The bytes of the file.
         * @return The Lua script that returns the list of tutorials. Empty if the file is invalid.
         */
        static std::string Convert(const std::vector<uint8_t>& data);

        /**
         * Retrieves the name of the Lua file of the tutorials that a field uses.
         *
         * @param[in] field_name Name of the field.
         * @return The name of the file without extension, empty if the field has no tutorials.
         */
        static std::string FileOfField(const std::string& field_name);
};
