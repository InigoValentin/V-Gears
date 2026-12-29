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
        enemy.raw_health = health;
        total_health_ += health;
        enemy.waits.fill(recharge_);
        enemies_.push_back(enemy);
    }

    bool SubmarineEnemies::Shoots(const size_t number, const std::array<int, 3>& ship) const{
        if (number >= enemies_.size()) return false;
        const Enemy& enemy = enemies_[number];
        if (enemy.destroyed || enemy.lock == NONE || enemy.distance >= reach_) return false;
        if (std::count(enemy.waits.begin(), enemy.waits.end(), 0) == 0) return false;
        // It has to look at the ship: the dot product of its heading and the direction to the ship (0x783c3f).
        const double x = (ship[0] - enemy.position[0]) / 4096.0;
        const double y = (ship[1] - enemy.position[1]) / 4096.0;
        const double z = (ship[2] - enemy.position[2]) / 4096.0;
        const double length = std::sqrt(x * x + y * y + z * z);
        if (length <= 0.0) return false;
        const int direction[3] = {(Cos(enemy.pitch) * Sin(enemy.yaw)) >> 12, -Sin(enemy.pitch), (Cos(enemy.pitch) * Cos(enemy.yaw)) >> 12};
        const double dot = (direction[0] * x + direction[1] * y + direction[2] * z) / length;
        return dot >= aim_cone_ / 4096.0;
    }

    void SubmarineEnemies::Fired(const size_t number){
        if (number >= enemies_.size()) return;
        for (int& wait : enemies_[number].waits){
            if (wait == 0){
                wait = recharge_;
                return;
            }
        }
    }

    namespace{
        /** The frames of the sinking: it goes down by half a unit, turns by 4 and drifts by a quarter (0x7836e2). */
        const int SINK = 0x800;
        const int TURN_STEP = 4;
        const int TURN_LIMIT = -0x300;
        /** A division by 4 that rounds towards zero, as the game does. */
        int Quarter(const int value){return (value + (value < 0 ? 3 : 0)) >> 2;}
    }

    void SubmarineEnemies::Step(const std::function<int(int, int)>& floor){
        for (Enemy& enemy : enemies_){
            for (int& wait : enemy.waits) if (wait > 0) -- wait;
            if (enemy.sinking){
                if (!floor || enemy.position[1] < floor(enemy.position[0], enemy.position[2])){
                    enemy.position[1] += SINK;
                    if (enemy.pitch > TURN_LIMIT) enemy.pitch -= TURN_STEP;
                    if (enemy.roll > TURN_LIMIT){
                        enemy.roll -= TURN_STEP;
                        enemy.position[0] += Quarter(enemy.direction[0]);
                        enemy.position[2] += Quarter(enemy.direction[2]);
                    }
                }
                else{
                    enemy.sinking = false;
                    enemy.gone = true;
                }
                continue;
            }
            if (!enemy.moving || enemy.destroyed) continue;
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
            for (size_t i = 0; i < 3; ++ i) enemy.direction[i] = direction[i];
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

    namespace{
        /** The frames that a state of the lock lasts after a pulse (0x2d), and the one of the first (0x3c). */
        const int LOCK_FRAMES = 45;
        const int PING_FRAMES = 60;
    }

    void SubmarineEnemies::Sonar(const std::array<int, 3>& ship, const std::array<int, 3>* front){
        if (range_ <= 0 || speed_ <= 0) return;
        for (Enemy& enemy : enemies_){
            if (enemy.destroyed){
                enemy.in_range = false;
                continue;
            }
            const double x = (enemy.position[0] - ship[0]) / 4096.0;
            const double y = (enemy.position[1] - ship[1]) / 4096.0;
            const double z = (enemy.position[2] - ship[2]) / 4096.0;
            const double length = std::sqrt(x * x + y * y + z * z);
            enemy.distance = static_cast<int>(length);
            // The enemy is in front of the ship when the direction to it is within the cone of the ship's heading (0x783c1e).
            enemy.in_front = true;
            if (front != nullptr && length > 0.0){
                const double dot = ((*front)[0] * x + (*front)[1] * y + (*front)[2] * z) / length;
                enemy.in_front = dot >= front_cone_;
            }
            if (enemy.distance > range_){
                enemy.in_range = false;
                enemy.lock = NONE;
                enemy.lock_timer = 0;
            }
            else{
                enemy.in_range = true;
                const int behind = radius_ - enemy.distance;
                if (behind >= 0 && behind <= window_){
                    switch (enemy.lock){
                        case NONE: enemy.lock = PING; enemy.lock_timer = PING_FRAMES; break;
                        case FADING: enemy.lock = LOCKABLE; enemy.lock_timer = LOCK_FRAMES; break;
                        case LOCKABLE: enemy.lock_timer = LOCK_FRAMES; break;
                        case LOCKED: enemy.lock_timer = LOCK_FRAMES; break;
                        default: break;
                    }
                }
                else if (enemy.lock == PING){
                    enemy.lock = FADING;
                    enemy.lock_timer = LOCK_FRAMES;
                }
            }
            if (-- enemy.lock_timer < 0){
                switch (enemy.lock){
                    case LOCKED: enemy.lock = LOCKABLE; enemy.lock_timer = LOCK_FRAMES; break;
                    case LOCKABLE: enemy.lock = FADING; enemy.lock_timer = LOCK_FRAMES; break;
                    case FADING:
                    case PING: enemy.lock = NONE; enemy.lock_timer = 0; break;
                    default: enemy.lock_timer = 0; break;
                }
            }
        }
        // 0x7844a8: a locked enemy that is out of range is lost; if none is locked, the nearest lockable one is.
        const int locked = Locked();
        bool keep = false;
        if (locked >= 0){
            Enemy& enemy = enemies_[static_cast<size_t>(locked)];
            if (enemy.in_range && enemy.in_front) keep = true;
            else if (enemy.in_range){
                // It went out of the cone: the lock is lost and it fades (0x7844f8).
                enemy.lock = FADING;
                enemy.lock_timer = LOCK_FRAMES;
            }
            else{
                enemy.lock = NONE;
                enemy.lock_timer = 0;
            }
        }
        if (!keep){
            int best = -1;
            for (size_t i = 0; i < enemies_.size(); ++ i){
                const Enemy& enemy = enemies_[i];
                if (enemy.in_range && enemy.in_front && enemy.lock == LOCKABLE && (best < 0 || enemy.distance < enemies_[static_cast<size_t>(best)].distance))
                    best = static_cast<int>(i);
            }
            if (best >= 0){
                enemies_[static_cast<size_t>(best)].lock = LOCKED;
                enemies_[static_cast<size_t>(best)].lock_timer = LOCK_FRAMES;
            }
        }
        // The pulse grows, and starts again from the ship when it is out of the range and the window (0x7908a4).
        radius_ += speed_;
        if (radius_ > range_ + window_){
            radius_ = 1;
            ++ pulses_;
        }
    }

    void SubmarineEnemies::Damage(const size_t enemy, const int amount){
        if (enemy >= enemies_.size() || enemies_[enemy].destroyed) return;
        Enemy& hit = enemies_[enemy];
        hit.health -= amount;
        hit.raw_health -= amount;
        if (hit.health > 0) return;
        hit.health = 0;
        hit.destroyed = true;
        hit.sinking = true;
        hit.moving = false;
        hit.in_range = false;
        hit.lock = NONE;
        hit.lock_timer = 0;
    }

    bool SubmarineEnemies::AllDown() const{
        if (enemies_.empty()) return false;
        for (const Enemy& enemy : enemies_) if (!enemy.destroyed) return false;
        return true;
    }

    int SubmarineEnemies::CountDown() const{
        int down = 0;
        for (const Enemy& enemy : enemies_) if (enemy.destroyed) ++ down;
        return down;
    }

    int SubmarineEnemies::RemainingHealth() const{
        int sum = 0;
        for (const Enemy& enemy : enemies_) if (!enemy.gone) sum += enemy.raw_health;
        return sum;
    }

    bool SubmarineEnemies::FirstDown() const{
        return !enemies_.empty() && enemies_.front().destroyed;
    }

    int SubmarineEnemies::Locked() const{
        for (size_t i = 0; i < enemies_.size(); ++ i) if (enemies_[i].lock == LOCKED) return static_cast<int>(i);
        return -1;
    }
}
