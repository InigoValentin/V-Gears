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
#include <cmath>
#include "modules/minigame/SubmarineEnemies.h"

namespace VGears{

    namespace{

        const double TWO_PI = 6.283185307179586;
        const int TURN = 4096;
        /** The enemies turn this much in a frame, in pitch and in yaw (0x78326d to 0x7833d0). */
        const int PITCH_STEP = 4;
        const int YAW_STEP = 8;
        /** The limits of the area, as for the ship of the player (0x7835a6). */
        const int WORLD_LIMIT = 0x800000;
        const int DEPTH_LIMIT = 0x400000;

        int Sin(const int angle){return static_cast<int>(std::lround(std::sin(angle * TWO_PI / TURN) * 4096.0));}

        int Cos(const int angle){return static_cast<int>(std::lround(std::cos(angle * TWO_PI / TURN) * 4096.0));}

        /** The angle to turn from one to another, the short way, in -2048 to 2048. */
        int Difference(const int from, const int to){
            int difference = ((to - from) % TURN + TURN) % TURN;
            if (difference > TURN / 2) difference -= TURN;
            return difference;
        }

        int Wrap(int angle){
            angle = ((angle + TURN / 2) % TURN + TURN) % TURN;
            return angle - TURN / 2;
        }

        /** Moves the angle towards the target by at most the step. */
        int Approach(const int angle, const int target, const int step){
            const int difference = Difference(angle, target);
            if (difference > 0) return Wrap(angle + std::min(step, difference));
            if (difference < 0) return Wrap(angle - std::min(step, -difference));
            return angle;
        }
    }

    void SubmarineEnemies::Add(const int model, const std::array<int, 3>& cell, const int pitch, const int yaw,
      const int speed, const int target_speed, const int node, const int health){
        Enemy enemy;
        enemy.model = model;
        for (size_t i = 0; i < 3; ++ i) enemy.position[i] = cell[i] * 64 * 4096;
        enemy.pitch = pitch;
        enemy.yaw = yaw;
        enemy.speed = speed;
        enemy.target_speed = target_speed;
        enemy.node = node;
        enemy.health = health;
        enemies_.push_back(enemy);
    }

    void SubmarineEnemies::Step(){
        for (Enemy& enemy : enemies_){
            if (!enemy.moving) continue;
            if (enemy.node >= 0 && static_cast<size_t>(enemy.node) < nodes_.size()){
                const Node& node = nodes_[static_cast<size_t>(enemy.node)];
                // The vector to the point, in units.
                const double x = (node.cell[0] * 64 * 4096 - enemy.position[0]) / 4096.0;
                const double y = (node.cell[1] * 64 * 4096 - enemy.position[1]) / 4096.0;
                const double z = (node.cell[2] * 64 * 4096 - enemy.position[2]) / 4096.0;
                const double distance = std::sqrt(x * x + y * y + z * z);
                // The direction is (cos(pitch) sin(yaw), -sin(pitch), cos(pitch) cos(yaw)) with the depth down.
                const int yaw = static_cast<int>(std::lround(std::atan2(x, z) * TURN / TWO_PI));
                const int pitch = static_cast<int>(std::lround(-std::atan2(y, std::sqrt(x * x + z * z)) * TURN / TWO_PI));
                enemy.pitch = Approach(enemy.pitch, pitch, PITCH_STEP);
                enemy.yaw = Approach(enemy.yaw, yaw, YAW_STEP);
                if (distance < node.radius) enemy.node = node.next;
            }
            const int direction[3] = {(Cos(enemy.pitch) * Sin(enemy.yaw)) >> 12, -Sin(enemy.pitch), (Cos(enemy.pitch) * Cos(enemy.yaw)) >> 12};
            std::array<int, 3> next = enemy.position;
            for (size_t i = 0; i < 3; ++ i) next[i] += static_cast<int>((static_cast<long long>(direction[i]) * enemy.speed) >> 12);
            if (next[0] < -WORLD_LIMIT || next[0] > WORLD_LIMIT || next[1] < 0 || next[1] > DEPTH_LIMIT
              || next[2] < -WORLD_LIMIT || next[2] > WORLD_LIMIT){
                enemy.moving = false;
                continue;
            }
            enemy.position = next;
            // The speed goes to its target by an eighth of the difference (0x7835e0 to 0x783655).
            int difference = enemy.target_speed - enemy.speed;
            if (difference < -8 || difference > 8) difference = (difference + (difference < 0 ? 7 : 0)) >> 3;
            else if (difference > 0) difference = 1;
            else if (difference < 0) difference = -1;
            enemy.speed += difference;
        }
    }
}
