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

#include <algorithm>
#include <cmath>
#include "engine/audio/AudioMix.h"

namespace AudioMix{

    float Gain(const float volume){
        // Volume and gain.
        static const float POINTS[][2] = {
          {0, 0.0f}, {16, 0.002f}, {32, 0.038f}, {48, 0.18f}, {64, 0.367f}, {80, 0.587f},
          {96, 0.78f}, {112, 0.915f}, {127, 1.0f}
        };
        if (volume <= 0.0f) return 0.0f;
        for (int i = 1; i < 9; ++ i){
            if (volume > POINTS[i][0]) continue;
            const float part = (volume - POINTS[i - 1][0]) / (POINTS[i][0] - POINTS[i - 1][0]);
            return POINTS[i - 1][1] + part * (POINTS[i][1] - POINTS[i - 1][1]);
        }
        return 1.0f;
    }

    float Pitch(const float pitch){
        const float value = std::max(-128.0f, std::min(127.0f, pitch));
        return 1.0f + value / (value < 0.0f ? 256.0f : 127.0f);
    }

    float Pan(const float pan){
        return std::max(-1.0f, std::min(1.0f, (pan - 64.0f) / 63.0f));
    }

    Ramp::Ramp(const float value): value_(value), target_(value){}

    void Ramp::Set(const float value, const float seconds){
        target_ = value;
        if (seconds <= 0.0f){
            value_ = value;
            speed_ = 0.0f;
        }
        else speed_ = (target_ - value_) / seconds;
    }

    bool Ramp::Update(const float delta){
        if (speed_ == 0.0f) return false;
        value_ += speed_ * delta;
        if ((speed_ > 0.0f && value_ >= target_) || (speed_ < 0.0f && value_ <= target_)){
            value_ = target_;
            speed_ = 0.0f;
        }
        return true;
    }

    float Ramp::Get() const{return value_;}
}
