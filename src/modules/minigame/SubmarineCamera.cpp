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

#include <algorithm>
#include <cstdlib>
#include "modules/minigame/SubmarineCamera.h"

namespace VGears{

    namespace{

        const char* const NAMES[] = {
            "view_step", "intro_pitch", "intro_start", "intro_lens_start", "intro_step", "end_pitch", "end_distance",
            "end_lens", "end_step", "lag_pitch_limit", "lag_yaw_limit", "lag_target_limit", "lag_pitch_step",
            "lag_yaw_step", "lag_pitch_return", "lag_yaw_return", "lag_yaw_wrap"
        };

        /** An angle in (-0x800, 0x800]: the way round that is shorter. */
        int Shortest(int angle){
            if (angle > 0x800) angle -= 0x1000;
            if (angle < -0x800) angle += 0x1000;
            return angle;
        }
    }

    bool SubmarineCamera::SetUp(const std::map<std::string, int>& constants){
        constants_ = constants;
        ready_ = true;
        for (const char* name : NAMES) if (constants_.count(name) == 0) ready_ = false;
        for (int view = 0; view < VIEWS; ++ view)
            for (const char* field : {"pitch", "yaw", "roll", "distance", "lens", "tilts", "lags"})
                if (constants_.count("view" + std::to_string(view) + "_" + field) == 0) ready_ = false;
        return ready_;
    }

    int SubmarineCamera::Constant(const std::string& name) const{
        const auto found = constants_.find(name);
        return found == constants_.end() ? 0 : found->second;
    }

    int SubmarineCamera::View(const int view, const char* field) const{
        return Constant("view" + std::to_string(view) + "_" + field);
    }

    void SubmarineCamera::Start(const int view, const int pitch, const int yaw){
        if (!ready_) return;
        view_ = std::max(0, std::min(3, view));
        map_ = false;
        offsets_ = {View(view_, "pitch"), View(view_, "yaw"), View(view_, "roll")};
        distance_ = View(view_, "distance");
        lens_ = View(view_, "lens");
        tilts_ = View(view_, "tilts") != 0;
        lags_ = View(view_, "lags") != 0;
        lag_pitch_ = pitch;
        lag_yaw_ = yaw;
        // 0x78ff3a: the stage starts far, turning once, and comes to the view.
        const std::array<int, 3> from = {offsets_[0] - Constant("intro_pitch"), offsets_[1], offsets_[2]};
        Swoop(from, offsets_, {Constant("intro_pitch"), TURN, 0}, Constant("intro_start"), distance_, Constant("intro_lens_start"),
          lens_, Constant("intro_step"));
        Update({0, 0, 0});
    }

    void SubmarineCamera::Swoop(const std::array<int, 3>& from, const std::array<int, 3>& target, const std::array<int, 3>& delta,
      const int from_distance, const int to_distance, const int from_lens, const int to_lens, const int step){
        from_ = from;
        target_ = target;
        delta_ = delta;
        from_distance_ = from_distance;
        to_distance_ = to_distance;
        from_lens_ = from_lens;
        to_lens_ = to_lens;
        progress_ = 0;
        step_ = step;
        moving_ = true;
    }

    void SubmarineCamera::ChangeView(const int view){
        // 0x78ef0a: the offsets that the camera has now, with the lag put in or out if the view works without it.
        int pitch = offsets_[0];
        const bool lags = View(view, "lags") != 0;
        if (!lags_ && lags) pitch += lag_pitch_;
        else if (lags_ && !lags) pitch -= lag_pitch_;
        const std::array<int, 3> from = {pitch, offsets_[1], offsets_[2]};
        const std::array<int, 3> target = {View(view, "pitch"), View(view, "yaw"), View(view, "roll")};
        std::array<int, 3> delta{};
        for (size_t i = 0; i < 3; ++ i) delta[i] = Shortest(((target[i] + 0x1000) & 0xfff) - ((from[i] + 0x1000) & 0xfff));
        Swoop(from, target, delta, distance_, View(view, "distance"), lens_, View(view, "lens"), Constant("view_step"));
        // The flags change at once.
        tilts_ = View(view, "tilts") != 0;
        lags_ = lags;
    }

    void SubmarineCamera::End(){
        if (!ready_) return;
        // 0x775618: the pitch goes to a number, the yaw and the roll stay but the yaw turns once.
        const std::array<int, 3> target = {Constant("end_pitch"), offsets_[1], offsets_[2]};
        Swoop(offsets_, target, {Constant("end_pitch") - offsets_[0], TURN, 0}, distance_, Constant("end_distance"), lens_,
          Constant("end_lens"), Constant("end_step"));
    }

    void SubmarineCamera::Nudge(const int delta, const bool snap, const int pitch){
        lag_pitch_ = snap ? pitch : lag_pitch_ + delta;
    }

    void SubmarineCamera::Lag(const uint16_t held, const int pitch, const int yaw){
        // 0x78e997: what the arrows ask of the lag, with the limits.
        int pitch_target = lag_pitch_;
        int yaw_target = lag_yaw_;
        bool pitch_held = false;
        bool yaw_held = false;
        if ((held & UP) != 0){
            pitch_held = true;
            pitch_target -= Constant("lag_pitch_step");
        }
        if ((held & DOWN) != 0){
            pitch_held = true;
            pitch_target += Constant("lag_pitch_step");
        }
        if ((held & RIGHT) != 0){
            yaw_held = true;
            yaw_target += Constant("lag_yaw_step");
        }
        if ((held & LEFT) != 0){
            yaw_held = true;
            yaw_target -= Constant("lag_yaw_step");
        }
        pitch_target = std::max(-Constant("lag_target_limit"), std::min(Constant("lag_target_limit"), pitch_target));
        if (yaw_target > 0x800) yaw_target -= 0x1000;
        if (yaw_target < -0x800) yaw_target += 0x1000;
        if (view_ == 2 || view_ == 3 || map_){
            // These views look where the arrows ask.
            lag_pitch_ = pitch_target;
            lag_yaw_ = yaw_target;
            return;
        }
        // The others follow the ship, slowly; the arrows hurry the lag up when the difference is large.
        const int pitch_limit = std::abs(Constant("lag_pitch_limit"));
        const int yaw_limit = std::abs(Constant("lag_yaw_limit"));
        const int pitch_difference = lag_pitch_ - pitch;
        if (pitch_held){
            if (pitch_difference <= -pitch_limit || pitch_difference >= pitch_limit) lag_pitch_ = pitch_target;
        }
        else if (pitch_difference < 0) lag_pitch_ += Constant("lag_pitch_return");
        else if (pitch_difference > 0) lag_pitch_ -= Constant("lag_pitch_return");
        int yaw_difference = lag_yaw_ - yaw;
        if (yaw_difference >= Constant("lag_yaw_wrap")) yaw_difference -= 0x1000;
        if (yaw_difference <= -Constant("lag_yaw_wrap")) yaw_difference += 0x1000;
        if (yaw_held){
            if (yaw_difference <= -yaw_limit || yaw_difference >= yaw_limit) lag_yaw_ = yaw_target;
        }
        else if (yaw_difference < 0) lag_yaw_ += Constant("lag_yaw_return");
        else if (yaw_difference > 0) lag_yaw_ -= Constant("lag_yaw_return");
    }

    void SubmarineCamera::Move(){
        // 0x78f1f3: the offsets, the distance and the projection go from where they were to where they have to be.
        if (progress_ >= 0x1000){
            offsets_ = target_;
            distance_ = to_distance_;
            lens_ = to_lens_;
            progress_ = 0;
            moving_ = false;
            return;
        }
        for (size_t i = 0; i < 3; ++ i) offsets_[i] = from_[i] + ((delta_[i] * progress_) >> 12);
        distance_ = from_distance_ + (((to_distance_ - from_distance_) * progress_) >> 12);
        lens_ = from_lens_ + (((to_lens_ - from_lens_) * progress_) >> 12);
        progress_ += step_;
    }

    void SubmarineCamera::Update(const std::array<int, 3>& tilt){
        // 0x78e310: the angles of the view are the offsets, what the arrows add and the lag of the pitch (if the view has it).
        angles_[0] = offsets_[0] + tilt[0] + (lags_ ? 0 : lag_pitch_);
        angles_[1] = lag_yaw_ + offsets_[1] + tilt[1];
        angles_[2] = offsets_[2] + tilt[2];
    }

    void SubmarineCamera::Step(const uint16_t pressed, const uint16_t held, const int pitch, const int yaw, const std::array<int, 3>& tilt){
        if (!ready_) return;
        Lag(held, pitch, yaw);
        if ((pressed & R2) != 0){
            // 0x78ee5b: the next view.
            view_ = (view_ + 1) % 4;
            ChangeView(view_);
            map_ = false;
        }
        else if ((pressed & R1) != 0){
            // 0x78eeb3: the map, or back to the view.
            map_ = !map_;
            ChangeView(map_ ? 4 : view_);
        }
        if (moving_) Move();
        Update(tilt);
    }
}
