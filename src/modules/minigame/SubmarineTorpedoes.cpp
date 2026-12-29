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
#include "modules/minigame/SubmarineTorpedoes.h"

namespace VGears{

    namespace{

        const double TWO_PI = 6.283185307179586;
        const int TURN = 4096;
        /** The limits of the area, as for the ship (0x7931c7). */
        const int WORLD_LIMIT = 0x800000;
        const int DEPTH_LIMIT = 0x400000;
        /** A torpedo lasts this many frames (0x30) and hits at this distance in units (0x20). */
        const int LIFETIME = 0x30;
        const int HIT_RADIUS = 0x20;
        /** The frames of an explosion (0xc), the ones that a lost torpedo has left at most (0x20) and the roll a frame. */
        const int EXPLOSION = 12;
        const int LOST_LIFETIME = 0x20;
        const int ROLL_STEP = 0x100;
        /** The torpedo loses the enemy when it is more than 60 degrees from it: the dot product of the directions. */
        const int GUIDANCE_LIMIT = 0x800;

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

        /** The turn of a frame (0x7926fe): a sixteenth of the difference, and if that is nothing an eighth, a fourth... */
        int Turn(const int difference){
            for (const int divisor : {16, 8, 4, 2}){
                const int step = difference / divisor;
                if (step != 0) return step;
            }
            return difference;
        }

        std::array<int, 3> Direction(const int yaw, const int pitch){
            return {(Cos(pitch) * Sin(yaw)) >> 12, -Sin(pitch), (Cos(pitch) * Cos(yaw)) >> 12};
        }

        /** The distance in units between two places in 1/4096 of a unit. */
        double Distance(const std::array<int, 3>& a, const std::array<int, 3>& b){
            const double x = (a[0] - b[0]) / 4096.0;
            const double y = (a[1] - b[1]) / 4096.0;
            const double z = (a[2] - b[2]) / 4096.0;
            return std::sqrt(x * x + y * y + z * z);
        }
    }

    void SubmarineTorpedoes::SetUp(const Settings& settings){
        settings_ = settings;
        Clear();
    }

    void SubmarineTorpedoes::Clear(){
        for (Torpedo& torpedo : torpedoes_) torpedo = Torpedo();
        waits_.fill(0);
        misses_ = 0;
        hits_ = 0;
        mine_hits_ = 0;
    }

    void SubmarineTorpedoes::Recharge(){
        for (int& wait : waits_) if (wait > 0) -- wait;
    }

    int SubmarineTorpedoes::Charged() const{
        return static_cast<int>(std::count(waits_.begin(), waits_.end(), 0));
    }

    bool SubmarineTorpedoes::Fire(const std::array<int, 3>& position, const std::array<int, 3>& right,
      const std::array<int, 3>& up, const int yaw, const int pitch, const int roll, const int speed, const int target){
        if (target < 0) return false;
        size_t launcher = 0;
        while (launcher < LAUNCHERS && waits_[launcher] != 0) ++ launcher;
        if (launcher >= LAUNCHERS) return false;
        size_t number = 0;
        while (number < COUNT && torpedoes_[number].state != FREE) ++ number;
        if (number >= COUNT) return false;
        Torpedo& torpedo = torpedoes_[number];
        const int side = (launcher & 1) != 0 ? -settings_.side : settings_.side;
        for (size_t i = 0; i < 3; ++ i) torpedo.position[i] = position[i] + right[i] * side + up[i] * settings_.up;
        torpedo.yaw = yaw;
        torpedo.pitch = pitch;
        torpedo.roll = roll;
        // The speed of the ship, unless it is under half of the top speed.
        torpedo.speed = std::max(speed, settings_.speed / 2);
        torpedo.timer = LIFETIME;
        torpedo.target = target;
        torpedo.state = GUIDED;
        torpedo.history.fill(torpedo.position);
        torpedo.trail_wait = settings_.trail_interval;
        waits_[launcher] = settings_.recharge;
        return true;
    }

    bool SubmarineTorpedoes::FireShot(const std::array<int, 3>& position, const int yaw, const int pitch, const int roll, const int speed){
        size_t number = 0;
        while (number < COUNT && torpedoes_[number].state != FREE) ++ number;
        if (number >= COUNT) return false;
        Torpedo& torpedo = torpedoes_[number];
        torpedo.position = position;
        torpedo.yaw = yaw;
        torpedo.pitch = pitch;
        torpedo.roll = roll;
        torpedo.speed = speed;
        torpedo.timer = LIFETIME;
        torpedo.target = PLAYER;
        torpedo.state = GUIDED;
        torpedo.history.fill(torpedo.position);
        torpedo.trail_wait = settings_.trail_interval;
        return true;
    }

    void SubmarineTorpedoes::Step(SubmarineEnemies& enemies, const std::function<int(int, int)>& floor, const Extras& extras){
        for (Torpedo& torpedo : torpedoes_){
            if (torpedo.state == FREE) continue;
            if (torpedo.state == MINE || torpedo.state == TIMEOUT || torpedo.state == HIT){
                if (-- torpedo.timer <= 0){
                    torpedo = Torpedo();
                }
                continue;
            }
            const bool at_player = torpedo.target == PLAYER;
            const bool alive = at_player ? (extras.player != nullptr && extras.player->alive)
              : torpedo.target >= 0 && static_cast<size_t>(torpedo.target) < enemies.Get().size()
              && !enemies.Get()[static_cast<size_t>(torpedo.target)].destroyed;
            if (torpedo.state == GUIDED && alive)
                torpedo.point = at_player ? extras.player->position : enemies.Get()[static_cast<size_t>(torpedo.target)].position;
            // The angles to the point, the way the enemies aim.
            const double x = (torpedo.point[0] - torpedo.position[0]) / 4096.0;
            const double y = (torpedo.point[1] - torpedo.position[1]) / 4096.0;
            const double z = (torpedo.point[2] - torpedo.position[2]) / 4096.0;
            const int want_yaw = static_cast<int>(std::lround(std::atan2(x, z) * TURN / TWO_PI));
            const int want_pitch = static_cast<int>(std::lround(-std::atan2(y, std::sqrt(x * x + z * z)) * TURN / TWO_PI));
            int dot = 0;
            if (torpedo.state == GUIDED){
                torpedo.yaw = Wrap(torpedo.yaw + Turn(Difference(torpedo.yaw, want_yaw)));
                torpedo.pitch = Wrap(torpedo.pitch + Turn(Difference(torpedo.pitch, want_pitch)));
                torpedo.roll = (torpedo.roll + ROLL_STEP) & 0xfff;
                const std::array<int, 3> heading = Direction(torpedo.yaw, torpedo.pitch);
                const std::array<int, 3> aim = Direction(want_yaw, want_pitch);
                dot = (heading[0] * aim[0] + heading[1] * aim[1] + heading[2] * aim[2]) >> 12;
                // The speed goes to the top one by a quarter of the difference (0x792ac2 to 0x792b19).
                const int difference = settings_.speed - torpedo.speed;
                if (difference > 4) torpedo.speed += difference / 4;
                else if (difference > 0) ++ torpedo.speed;
                else if (difference < 0) -- torpedo.speed;
            }
            const std::array<int, 3> direction = Direction(torpedo.yaw, torpedo.pitch);
            for (size_t i = 0; i < 3; ++ i) torpedo.position[i] += static_cast<int>((static_cast<long long>(direction[i]) * torpedo.speed) >> 12);
            const std::array<int, 3>& at = torpedo.position;
            if (at[0] < -WORLD_LIMIT || at[0] > WORLD_LIMIT || at[2] < -WORLD_LIMIT || at[2] > WORLD_LIMIT
              || at[1] < 0 || at[1] > DEPTH_LIMIT){
                torpedo = Torpedo();
                continue;
            }
            // The trail takes the place every few frames, while the torpedo flies (0x793207 to 0x793247).
            if (-- torpedo.trail_wait <= 0){
                for (size_t i = HISTORY - 1; i > 0; -- i) torpedo.history[i] = torpedo.history[i - 1];
                torpedo.history[0] = torpedo.position;
                torpedo.trail_wait = settings_.trail_interval;
            }
            // The floor (0x793375): under it, the torpedo explodes.
            const bool under_floor = at[1] > floor(at[0], at[2]);
            const bool on_mine = !under_floor && extras.mines && extras.mines(at);
            if (under_floor || on_mine){
                if (on_mine) ++ mine_hits_;
                torpedo.state = MINE;
                torpedo.timer = EXPLOSION;
                torpedo.target = -1;
                continue;
            }
            const bool near = Distance(at, torpedo.point) < HIT_RADIUS;
            if (torpedo.timer <= 0){
                ++ misses_;
                torpedo.state = TIMEOUT;
                torpedo.timer = EXPLOSION;
                torpedo.target = -1;
            }
            else if (torpedo.state == GUIDED){
                if (near){
                    ++ hits_;
                    if (alive && at_player) extras.player->damage += settings_.damage;
                    else if (alive) enemies.Damage(static_cast<size_t>(torpedo.target), settings_.damage);
                    torpedo.state = HIT;
                    torpedo.timer = EXPLOSION;
                    torpedo.target = -1;
                }
                else{
                    if (dot < GUIDANCE_LIMIT || !alive){
                        ++ misses_;
                        torpedo.state = STRAIGHT;
                        torpedo.target = -1;
                        torpedo.timer = std::min(torpedo.timer, LOST_LIFETIME);
                    }
                    -- torpedo.timer;
                }
            }
            else{
                if (near){
                    ++ misses_;
                    torpedo.state = TIMEOUT;
                    torpedo.timer = EXPLOSION;
                }
                else -- torpedo.timer;
            }
        }
    }
}
