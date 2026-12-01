/*
 * V-Gears
 * Copyright (C) 2022 V-Gears Team
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#include <cmath>
#include "engine/entity/Glint.h"

namespace Glint{

    float Level(const float seconds){
        if (seconds < 0.0f) return 0.0f;
        const float time = std::fmod(seconds, PERIOD);
        if (time >= DURATION) return 0.0f;
        // Up and down in a line.
        const float part = time / DURATION;
        return PEAK * (1.0f - std::fabs(2.0f * part - 1.0f));
    }
}
