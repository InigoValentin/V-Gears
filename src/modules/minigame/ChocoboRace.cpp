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
#include "modules/minigame/ChocoboRace.h"

namespace VGears{

    namespace{

        const double PI = 3.14159265358979323846;
        const int TURN = 4096;
        /** The first guide of the racers, and the one where they are no longer ranked when they pass it. */
        const int START_GUIDE = 10;
        const int FINISH_MARGIN = 10;
        const int LATERAL_MIN = 48;
        const int LATERAL_MAX = 216;
        /** The racers are in a row at the start, the lateral position of the first and the spacing. */
        const int START_LATERAL = 16;
        const int START_SPACING = 224;
        const int RANDOM_AI = 0x1388;
        const int RANDOM_RANGE = 0x8000;

        int Sin(const int heading){return static_cast<int>(std::lround(std::sin(heading * 2 * PI / TURN) * 4096));}

        int Cos(const int heading){return static_cast<int>(std::lround(std::cos(heading * 2 * PI / TURN) * 4096));}

        /** The heading of a direction (x, z), with 0 towards -z. */
        int Heading(const double x, const double z){
            const double turns = std::atan2(x, -z) / (2 * PI);
            return (static_cast<int>(std::lround(turns * TURN)) % TURN + TURN) % TURN;
        }
    }

    ChocoboRace::ChocoboRace(const Config& config, const uint32_t seed): config_(config), random_(seed){
        for (int i = 0; i < RACERS; ++ i){
            Racer& racer = racers_[i];
            racer.guide = START_GUIDE;
            racer.next = Wrap(START_GUIDE + 1);
            racer.lateral = START_LATERAL + i * START_SPACING / RACERS;
            SetAi(racer, i);
            const auto point = TrackPoint(racer.guide, racer.lateral);
            racer.position = point;
            const auto next = TrackPoint(racer.next, racer.lateral);
            racer.heading = racer.target_heading = Heading(next[0] - point[0], next[2] - point[2]);
        }
    }

    int ChocoboRace::Wrap(const int guide) const{
        const int count = static_cast<int>(config_.guides.size());
        return count > 0 ? guide % count : 0;
    }

    void ChocoboRace::SetAi(Racer& racer, const int index){
        const ClassStats stats = config_.classes.empty() ? ClassStats() : config_.classes[
          std::min<size_t>(std::max(config_.race_class, 0), config_.classes.size() - 1)
        ];
        racer.human = false;
        racer.dash_speed = stats.dash_base + Random() % std::max(stats.dash_range, 1);
        racer.max_speed = stats.run_base + Random() % std::max(stats.run_range, 1);
        racer.response = 50;
        racer.handling = 100;
        racer.max_stamina = racer.stamina = stats.dash_base + Random() % 300;
        racer.cunning = (Random() & 1) != 0 ? 50 : 100;
        racer.type = (Random() & 7) != 0 ? 0 : 2;
        racer.ai_style = Random() & 3;
        racer.colour = Random() & 3;
        racer.terrain = 3;
        racer.speed = racer.max_speed;
        racer.forward_speed = racer.max_speed / 2;
        racer.target_speed = racer.max_speed;
        racer.place = index;
        // The skill level and the steering rate come from the cunning.
        if (racer.cunning < 40){racer.level = 3; racer.steer = (40 - racer.cunning) / 10;}
        else if (racer.cunning < 60){racer.level = 2; racer.steer = (60 - racer.cunning) / 5;}
        else if (racer.cunning < 80){racer.level = 1; racer.steer = (80 - racer.cunning) / 5;}
        else{racer.level = 0; racer.steer = (110 - racer.cunning) / 5;}
    }

    void ChocoboRace::SetPlayer(const PlayerStats& stats){
        Racer& racer = racers_[0];
        racer.human = true;
        has_player_ = true;
        racer.dash_speed = stats.dash_speed;
        racer.max_speed = stats.run_speed;
        racer.response = stats.response;
        racer.handling = stats.handling;
        racer.cunning = stats.cunning;
        racer.type = stats.type;
        racer.colour = Random() & 3;
        racer.body = stats.colour;
        racer.terrain = stats.terrain;
        racer.max_stamina = racer.stamina = stats.stamina;
        racer.speed = racer.max_speed;
        racer.forward_speed = racer.max_speed / 2;
        racer.target_speed = racer.max_speed;
        const int cunning = stats.cunning;
        if (cunning < 40){racer.level = 3; racer.steer = (40 - cunning) / 10;}
        else if (cunning < 60){racer.level = 2; racer.steer = (60 - cunning) / 5;}
        else if (cunning < 80){racer.level = 1; racer.steer = (80 - cunning) / 5;}
        else{racer.level = 0; racer.steer = (110 - cunning) / 5;}
    }

    std::array<int, 3> ChocoboRace::TrackPoint(const int guide, const int lateral) const{
        std::array<int, 3> point{};
        if (config_.guides.empty()) return point;
        const Guide& g = config_.guides[Wrap(guide)];
        for (int i = 0; i < 3; ++ i) point[i] = (g.left[i] * lateral + g.right[i] * (256 - lateral)) / 256;
        return point;
    }

    bool ChocoboRace::AllFinished() const{
        return std::all_of(racers_.begin(), racers_.end(), [](const Racer& r){return r.finished;});
    }

    std::array<int, ChocoboRace::RACERS> ChocoboRace::Ranks() const{
        std::array<double, RACERS> progress{};
        for (int i = 0; i < RACERS; ++ i){
            const Racer& racer = racers_[i];
            if (racer.finished){progress[i] = 1e12 - racer.place; continue;}
            const auto next = TrackPoint(racer.next, racer.lateral);
            const double dx = next[0] - racer.position[0];
            const double dz = next[2] - racer.position[2];
            progress[i] = racer.guide * 1e6 - std::sqrt(dx * dx + dz * dz);
        }
        std::array<int, RACERS> ranks{};
        for (int i = 0; i < RACERS; ++ i){
            ranks[i] = 1;
            for (int j = 0; j < RACERS; ++ j) if (progress[j] > progress[i]) ++ ranks[i];
        }
        return ranks;
    }

    void ChocoboRace::Tick(const Input& input){
        if (config_.guides.size() < static_cast<size_t>(START_GUIDE + FINISH_MARGIN + 2)) return;
        ++ ticks_;
        if ((ticks_ & 15) == 0 || ticks_ == 1){
            const auto ranks = Ranks();
            for (int i = 0; i < RACERS; ++ i) if (!racers_[i].finished) racers_[i].place = ranks[i];
        }
        for (int i = 0; i < RACERS; ++ i) Update(i, input);
    }

    void ChocoboRace::Update(const int index, const Input& input){
        Racer& racer = racers_[index];
        const int count = static_cast<int>(config_.guides.size());
        const Guide& guide = config_.guides[racer.guide];
        if (racer.finished){
            // After the line the racer slows down and goes on straight.
            racer.speed = racer.speed * 15 / 16;
            racer.target_speed = racer.speed;
            racer.forward_speed = racer.speed;
            racer.turbo_timer = 0;
            Move(racer);
            return;
        }
        const int speed_max = racer.max_speed;
        // The command to speed up or slow down.
        if (racer.human){
            // The buttons set the command (ff7.exe, 0x76a512): they do not add to it, so holding one does not make
            // the speed grow or collapse. Nothing works when the stamina is gone.
            if (racer.stamina > 0){
                if (input.accelerate) racer.command = 2;
                if (input.brake) racer.command = -2;
                if (input.turbo) racer.turbo_timer = 2;
            }
            if (Random() % 64 < racer.handling){
                if (input.left) racer.lateral += racer.steer + (racer.handling >> 5);
                if (input.right) racer.lateral -= racer.steer + (racer.handling >> 5);
            }
            // A chocobo with low handling wobbles sideways when any button is pressed (0x76a868), and that costs
            // stamina now and then, or excites a chocobo of type 2.
            if ((input.left || input.right || input.accelerate || input.brake || input.turbo) &&
              racer.handling < static_cast<int>(Random() & 0x1f)){
                racer.lateral += (static_cast<int>(Random() & 3) - 1) * (25 - racer.handling / 2);
                if (racer.stamina > 0 && (Random() & 7) == 0){
                    racer.stamina -= racer.max_stamina / 500;
                    if (racer.type == 2) racer.turbo_timer = 10;
                }
            }
        }
        else{
            if (Random() % RANDOM_RANGE < RANDOM_AI){
                switch (racer.ai_style){
                    case 2:
                        if (racer.stamina > racer.max_stamina / 3) racer.command = 20;
                        else racer.command = racer.speed > speed_max * 10 / 9 ? -10 : 2;
                        break;
                    default:
                        if (racer.speed > speed_max * 5 / 4) racer.command = -5;
                        else racer.command = racer.speed < speed_max * 9 / 10 ? 3 : 0;
                }
            }
            // The lane that the racer prefers, a little to one side if there is another racer near.
            const int ideal = guide.lane[racer.level];
            const int step = std::max(racer.steer, 1);
            if (racer.lateral < ideal) racer.lateral += std::min(step, ideal - racer.lateral);
            else if (racer.lateral > ideal) racer.lateral -= std::min(step, racer.lateral - ideal);
            for (int j = 0; j < RACERS; ++ j){
                if (j == index || racers_[j].finished) continue;
                const int ahead = racers_[j].guide - racer.guide;
                if (ahead >= 0 && ahead <= 20 && std::abs(racers_[j].lateral - racer.lateral) < 16){
                    racer.lateral += (Random() & 1) != 0 ? step : -step;
                    break;
                }
            }
        }
        racer.lateral = std::max(LATERAL_MIN, std::min(LATERAL_MAX, racer.lateral));
        // The speed: a command changes it, within a limit.
        if (racer.turbo_timer <= 0 && Random() % 64 < racer.handling){
            racer.speed += racer.speed * racer.command / 100;
            racer.speed = std::min(racer.speed, speed_max * 5 / 4);
            if (racer.speed > speed_max){
                racer.stamina -= (racer.speed - speed_max) >> 7;
                if (racer.stamina < 0) racer.speed = speed_max;
            }
        }
        if (racer.command > 0) -- racer.command;
        else if (racer.command < 0) ++ racer.command;
        if (racer.turbo_timer > 0){
            -- racer.turbo_timer;
            racer.stamina -= racer.max_stamina / 300;
            racer.target_speed = racer.dash_speed;
        }
        else racer.target_speed += (racer.speed - racer.target_speed) * racer.response / 100;
        if (racer.stamina < 0) racer.stamina = 0;
        if (index > 1 && racer.type == 1) racer.target_speed = racer.target_speed * 9 / 10;
        // The speed forward, with the changes of the track, the tiredness, the rank and the terrain.
        int forward = guide.speed_change[racer.level] * racer.target_speed / 1024 + racer.target_speed;
        racer.tired = racer.stamina <= 5;
        if (racer.tired) forward -= forward / 4;
        else if (racer.human) forward += forward / 8;
        if (racer.turbo_timer <= 0 && index < 3 && racer.guide < config_.sprint_guide)
            forward -= forward / (index + (racer.ai_style == 2 ? 8 : 7));
        forward -= forward * (racer.terrain & guide.terrain_mask) / 4;
        racer.forward_speed = forward;
        Collide(index);
        Move(racer);
        // The next guide is passed when the racer crosses the line from the center of that guide to the side.
        for (int i = 0; i < 2; ++ i){
            const auto now = TrackPoint(racer.next, racer.lateral);
            const auto before = TrackPoint(racer.guide, racer.lateral);
            const long dot = static_cast<long>(racer.position[0] - now[0]) * (now[0] - before[0]) +
              static_cast<long>(racer.position[2] - now[2]) * (now[2] - before[2]);
            if (dot < 0) break;
            racer.guide = racer.next;
            racer.next = Wrap(racer.guide + 1);
        }
        if (racer.guide > count - FINISH_MARGIN){
            racer.finished = true;
            racer.place = ++ finished_count_;
        }
    }

    void ChocoboRace::Collide(const int index){
        // The racers that are closer than 150 units push each other away (ff7.exe, 0x769b50): each is moved by
        // the forward speed of the other divided by 128, and the one that is updated loses an eighth of its speed,
        // to 100 at least.
        Racer& racer = racers_[index];
        if (racer.bump_timer >= 0) -- racer.bump_timer;
        for (int j = 0; j < RACERS; ++ j){
            if (j == index) continue;
            Racer& other = racers_[j];
            const double dx = racer.position[0] - other.position[0];
            const double dz = racer.position[2] - other.position[2];
            const double distance = std::sqrt(dx * dx + dz * dz);
            if (distance >= 150 || distance <= 0) continue;
            if (other.forward_speed == 0 || racer.forward_speed == 0) continue;
            if (racer.bump_timer < 0){
                racer.bump_timer = 30;
                ++ racer.bumps;
            }
            const double ux = dx / distance;
            const double uz = dz / distance;
            racer.position[0] += static_cast<int>(ux * other.forward_speed / 128);
            racer.position[2] += static_cast<int>(uz * other.forward_speed / 128);
            racer.forward_speed = std::max(racer.forward_speed - racer.forward_speed / 8, 100);
            other.position[0] -= static_cast<int>(ux * racer.forward_speed / 128);
            other.position[2] -= static_cast<int>(uz * racer.forward_speed / 128);
        }
    }

    void ChocoboRace::Move(Racer& racer){
        const auto target = TrackPoint(racer.next, racer.lateral);
        racer.target_heading = Heading(target[0] - racer.position[0], target[2] - racer.position[2]);
        int delta = racer.target_heading - racer.heading;
        if (delta > TURN / 2) delta -= TURN;
        else if (delta < -TURN / 2) delta += TURN;
        racer.heading = ((racer.heading + delta / 4) % TURN + TURN) % TURN;
        racer.accumulator[0] += Sin(racer.heading) * racer.forward_speed / 64;
        racer.accumulator[1] -= Cos(racer.heading) * racer.forward_speed / 64;
        racer.position[0] += racer.accumulator[0] >> 12;
        racer.position[2] += racer.accumulator[1] >> 12;
        racer.accumulator[0] &= 0xfff;
        racer.accumulator[1] &= 0xfff;
        // The height is the one of the track between the two guides, smoothed.
        const auto from = TrackPoint(racer.guide, racer.lateral);
        const auto to = TrackPoint(racer.next, racer.lateral);
        const double length = std::hypot(to[0] - from[0], to[2] - from[2]);
        double along = 0;
        if (length > 0){
            along = ((racer.position[0] - from[0]) * (to[0] - from[0]) +
              (racer.position[2] - from[2]) * (to[2] - from[2])) / (length * length);
            along = std::max(0.0, std::min(1.0, along));
        }
        const int height = static_cast<int>(from[1] + (to[1] - from[1]) * along);
        racer.position[1] = (racer.position[1] + height) / 2;
    }
}
