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

#include <map>
#include <string>
#include <utility>
#include <vector>
#include "common/TypeDefine.h"

/**
 * Comments for the decompiled scripts of the world map: what runs each function, and what the numbers of
 * the calls stand for. Only comments are added: the code is not changed.
 */
class WorldScriptComments{

    public:

        /** The texts of the world map, by their number. */
        typedef std::map<int, std::string> Messages;

        /** The field of each exit, by its record of FIELD.TBL (the number the scripts use) and scenario. */
        typedef std::map<std::pair<int, int>, std::string> Places;

        /**
         * Constructor.
         *
         * @param[in] messages The texts.
         * @param[in] places The fields of the exits.
         */
        WorldScriptComments(Messages messages, Places places);

        /**
         * Reads the texts of the world map from the file that the installer writes (world/texts.xml), as
         * plain text.
         *
         * @param[in] path Path of the file.
         * @return The texts, empty if the file can't be read.
         */
        static Messages ReadMessages(const std::string& path);

        /**
         * Reads the fields of the exits.
         *
         * @param[in] field_table The contents of FIELD.TBL.
         * @param[in] field_names The names of the fields, by ID.
         * @return The fields.
         */
        static Places ReadPlaces(const std::vector<u8>& field_table, const std::vector<std::string>& field_names);

        /**
         * Adds the comments to the functions of a map.
         *
         * @param[in] event_data The event file, which starts with the types of the functions.
         * @param[in,out] functions The code of each function, empty for the ones that are not in the script.
         * @param[in] map_name Name of the map (wm0, wm2 or wm3).
         */
        void Annotate(
          const std::vector<u8>& event_data, std::vector<std::string>& functions, const std::string& map_name
        ) const;

    private:

        /** The function of each system function and of each event of an entity type. */
        struct Tables{
            std::map<int, size_t> system;
            std::map<std::pair<int, int>, size_t> entity;
        };

        /**
         * Gets the comment of the header of a function: what runs it.
         */
        static std::string Header(unsigned int type, const std::string& map_name);

        /**
         * Adds to a line of code the meaning of its numbers.
         */
        std::string AnnotateLine(const std::string& line, const Tables& tables) const;

        Messages messages_;

        Places places_;
};
