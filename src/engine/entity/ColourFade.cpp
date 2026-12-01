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

#include "engine/entity/ColourFade.h"

void ColourFade::Set(const int (&from)[3], const int (&to)[3], const int (&step)[3]){
    for (int i = 0; i < 3; ++ i){
        current_[i] = from[i];
        target_[i] = to[i];
        step_[i] = (to[i] < 0 && step[i] > 0) ? -step[i] : step[i];
    }
    reached_ = false;
}

bool ColourFade::Step(int (&colour)[3]){
    for (int i = 0; i < 3; ++ i) colour[i] = current_[i];
    if (reached_) return true;
    int channels = 0;
    for (int i = 0; i < 3; ++ i){
        current_[i] += step_[i];
        const bool there
          = (step_[i] >= 0) ? current_[i] >= target_[i] : current_[i] <= target_[i];
        if (!there) continue;
        current_[i] = target_[i];
        ++ channels;
    }
    reached_ = (channels == 3);
    return false;
}
