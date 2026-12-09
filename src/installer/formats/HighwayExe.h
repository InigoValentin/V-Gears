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

#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include "installer/effects/ExeImage.h"

/**
 * What the motorbike chase takes from ff7.exe: the numbers of its rules, which are operands of its
 * instructions, and its table of models and animations.
 */
namespace HighwayExe{

    /** Where a number is. */
    struct Operand{
        /** Name of the rule, see HIGHWAY_RULES in modules/minigame/HighwayGame.h. */
        const char* name;
        uint32_t address;
        /** Bytes it takes. */
        int size;
        bool is_signed;
    };

    /** A model of the chase. */
    struct Model{
        /** Name of its HRC file, without extension. */
        std::string name;
        /** Names of its A files, in the order the code uses them. */
        std::vector<std::string> animations;
    };

    struct Tables{
        std::map<std::string, int> rules;
        std::vector<Model> models;
        /** Names of the RSD files of the scenery, by their number. The first one means none. */
        std::vector<std::string> pieces;
        /** Names of the textures of the asphalt, by their number. */
        std::vector<std::string> asphalt;
        /** Names of the textures of the barriers, which repeat along the road. */
        std::vector<std::string> barriers;
        /** Pieces of the background: skyline, clouds, pillars and sky. */
        std::vector<int> background;
        /** How much bigger than their files the characters, their vehicles and the Motor Ball are drawn. */
        float model_scale = 1;
        float piece_scale = 1;
        float background_scale = 1;
        /** Units under the view that the background is drawn. */
        float background_drop = 0;
        /** Field of view of the camera, up and down, in degrees. */
        float camera_fov = 0;
    };

    /** The rule that the installer uses itself, see HighwayData. */
    extern const char* const TIMELINE_DELAY;

    /** The places of all the numbers. */
    const std::vector<Operand>& Operands();


    /**
     * Whether the code of the chase is the one the places of the numbers are for.
     */
    bool IsKnownVersion(const ExeImage& exe);

    /**
     * Reads the numbers and the models, without checking the version.
     *
     * @throws std::runtime_error If the executable doesn't have them.
     */
    Tables ReadTables(const ExeImage& exe);

    /**
     * Reads the numbers and the models of a known version.
     *
     * @throws std::runtime_error If the version is not known.
     */
    Tables Read(const ExeImage& exe);
}
