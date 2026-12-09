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

/**
 * Gets the name of a type of model of the world map, for the comments of the scripts.
 *
 * The names come from the model tables of ff7.exe, see WorldModelTable.h.
 *
 * @param[in] type The type.
 * @return Its name, nullptr if there is no such type.
 */
inline const char* WorldModelName(const int type){
    static const char* const NAMES[] = {
        "Cloud", "Tifa", "Cid", "Highwind", "Chocobo", "Tiny Bronco", "Buggy", "Cannon", "Warship", "Tail",
        "Diamond Weapon", "Ultimate Weapon", "Condor", "Submarine", "Gold Saucer", "Rocket", "Rocket Base",
        "Gernika", "Underwater mark", "Chocobo (2)", "Midgar cannon", "Snowpole 1", "Snowpole 2",
        "Snowpole 3", "Barrier", "Rock", "Coral key", "Sea object", "Submarine (2)", "Ruby Weapon",
        "Emerald Weapon"
    };
    if (type < 0 || type >= static_cast<int>(sizeof(NAMES) / sizeof(NAMES[0]))) return nullptr;
    return NAMES[type];
}
