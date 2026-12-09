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
#include "modules/minigame/HighwayCamera.h"

namespace VGears{

    namespace{

        /** A whole frame of a path. */
        const long long FRAME = 0x10000;
    }

    void HighwayCamera::Start(const HighwayGame::Rules& rules, const std::vector<std::vector<int>>& paths){
        rules_ = rules;
        paths_ = paths;
        mode_ = CHASE;
        time_ = 0;
        speed_ = 0;
        roadside_ = 0;
    }

    void HighwayCamera::PlayPath(const int path, const int speed){
        if (path < 0 || path >= static_cast<int>(paths_.size()) || paths_[path].size() < 6) return;
        mode_ = PATH;
        path_ = path;
        speed_ = speed;
        time_ = 0;
    }

    void HighwayCamera::Roadside(const float travelled, const int ahead){
        mode_ = ROADSIDE;
        roadside_ = travelled + rules_.rider_ahead + ahead;
    }

    void HighwayCamera::Do(const Event event, const float travelled){
        switch (event){
            case BACK_TO_CHASE: Chase(); break;
            case INTRO: PlayPath(rules_.intro_path, rules_.intro_speed); break;
            case ROADSIDE_FAR: Roadside(travelled, rules_.roadside_far); break;
            case ROADSIDE_NEAR: Roadside(travelled, rules_.roadside_near); break;
        }
    }

    void HighwayCamera::Advance(){
        if (mode_ != PATH) return;
        time_ += speed_;
        // It ends right before the last frame of the path.
        if (time_ >= static_cast<long long>(paths_[path_].size() / 3 - 1) * FRAME) mode_ = CHASE;
    }

    HighwayCamera::View HighwayCamera::GetView(
      const float travelled, const HighwayGame::Body& cloud, const float nearest
    ) const{
        View view;
        // It rises over what is close to it, and when Cloud falls behind.
        if (nearest < rules_.lift_distance) view.lift = (rules_.lift_distance - nearest) / 4;
        const float back = std::max(0.0f, (cloud.z * 256 - rules_.rear_z) / 2048);
        view.lift = std::max(view.lift, back);

        view.target.x = cloud.x;
        view.target.z = cloud.z;
        if (mode_ == ROADSIDE){
            view.eye.x = rules_.roadside_x;
            view.eye.z = roadside_ - travelled - rules_.rider_ahead;
            view.eye.height = rules_.roadside_height;
            return view;
        }
        view.target.height = rules_.target_height - 2 * back;
        view.eye.x = rules_.lateral_over == 0
          ? 0 : -cloud.x / 2 * rules_.lateral_times / rules_.lateral_over;
        view.eye.z = cloud.z / 2;
        view.eye.height = rules_.eye_height;
        if (mode_ != PATH) return view;
        // The path is added to where the camera would be, mirrored across the road.
        const std::vector<int>& path = paths_[path_];
        const size_t frame = static_cast<size_t>(time_ / FRAME);
        const float part = static_cast<float>(time_ % FRAME) / FRAME;
        float offset[3];
        for (int axis = 0; axis < 3; ++ axis){
            const int from = path[frame * 3 + axis];
            const int to = path[(frame + 1) * 3 + axis];
            offset[axis] = from + (to - from) * part;
        }
        view.eye.x -= offset[0];
        view.eye.height += offset[1];
        view.eye.z += offset[2];
        return view;
    }
}
