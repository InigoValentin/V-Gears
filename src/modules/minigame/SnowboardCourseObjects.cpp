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
#include <cstdlib>
#include "modules/minigame/SnowboardCourseObjects.h"

namespace VGears{

    namespace{

        /** States of the rider: crashes, after which nothing is hit for a while, a tumble and the side hits. */
        const int CRASH_A = 10;
        const int TUMBLE = 11;
        const int CRASH_B = 12;
        const int CRASH_C = 14;
        const int SIDE_HIT = 8;
        /** The triangles of a row of a block, and the first of the right half of a row. */
        const int ROW_CELLS = 12;
        const int RIGHT_CELLS = 6;
        /** The reactions by speed: the fast ones come after the slow ones. */
        const int FAST_REACTIONS = 2;
        /** Angles of the PlayStation: 4096 to the turn. */
        const double TURN = 4096.0;
        const double ONE = 4096.0;
        /** The bob is twice the sine. */
        const int BOB_SCALE = 2;
        const double PI = 3.14159265358979323846;

        /** The sine of the PlayStation (0x661ff8): an angle in 4096ths of a turn, in 4096ths. */
        int Rsin(const int angle){
            return static_cast<int>(std::sin(static_cast<double>(angle) * 2.0 * PI / TURN) * ONE);
        }
    }

    void SnowboardCourseObjects::Clear(){
        objects_.clear();
        track_starts_.clear();
        gates_.clear();
        balloons_ = Balloons();
        counters_.clear();
        frames_.clear();
        rises_.clear();
        there_.clear();
        hit_.clear();
        live_.clear();
        pieces_.clear();
        sounds_.clear();
        motions_.clear();
        points_ = 0;
        time_attack_ = false;
    }

    void SnowboardCourseObjects::Start(const bool story){
        story_ = story;
        sounds_.clear();
        there_.assign(objects_.size(), true);
        hit_.assign(objects_.size(), false);
        live_.assign(objects_.size(), Live());
        for (size_t i = 0; i < objects_.size(); ++ i){
            live_[i].block = objects_[i].block;
            live_[i].radius = objects_[i].radius;
            live_[i].angles = objects_[i].angles;
            live_[i].position = objects_[i].origin;
            live_[i].models = objects_[i].models;
            if (objects_[i].parent >= 0) there_[i] = false;
        }
        counters_.clear();
        for (const Object& object : objects_) counters_.push_back(object.counter);
        frames_.assign(objects_.size(), 0);
        rises_.assign(objects_.size(), 0);
        for (size_t i = 0; i < objects_.size(); ++ i){
            if (!IsBalloon(i)) continue;
            frames_[i] = (counters_[i] >> balloons_.frame_shift) & balloons_.frame_mask;
        }
        points_ = 0;
        time_attack_ = false;
    }

    int SnowboardCourseObjects::GlobalBlock(const int track, const int block) const{
        if (track < 0 || track >= static_cast<int>(track_starts_.size())) return -1;
        return track_starts_[track] + block;
    }

    void SnowboardCourseObjects::Step(SnowboardRide& ride, const int last_made){
        const int current = GlobalBlock(ride.GetTrack(), ride.GetBlock());
        // The rider is taken once, before the objects can put it back.
        const std::array<int, 3> rider = ride.GetUnits();
        for (size_t i = 0; i < objects_.size(); ++ i){
            if (!there_[i]) continue;
            const Object& object = objects_[i];
            if (object.parent >= 0){
                // A piece goes with the block it was made in.
                if (!(!story_ && object.persistent) && live_[i].block < current) there_[i] = false;
                else MovePiece(i, current);
                continue;
            }
            // The objects of the blocks behind go away (in the Gold Saucer, not the ones that stay).
            const bool stays = !story_ && object.persistent;
            if (!stays && live_[i].block < current){
                there_[i] = false;
                continue;
            }
            // What the code of the balloons does with a hit of the step before (0x72ded8, 0x7326c3): the
            // balloon goes, and gives its points, or starts the time attack, or speeds the rider up.
            if (hit_[i] && (object.points != 0 || object.special != NONE)){
                there_[i] = false;
                points_ += object.points;
                if (object.sound != 0) sounds_.push_back(object.sound);
                if (object.special == BOOST) ride.SetBoost(true);
                if (object.special == TIME_ATTACK && !time_attack_){
                    time_attack_ = true;
                    // From then on, ff7.exe makes only the objects of the time attack.
                    for (size_t o = 0; o < objects_.size(); ++ o){
                        if (objects_[o].block > last_made && !objects_[o].time_attack) there_[o] = false;
                    }
                }
                continue;
            }
            if (IsBalloon(i)) Animate(i);
            if (object.motion >= 0 && object.motion < static_cast<int>(motions_.size())){
                Move(i, current, ride);
                if (!there_[i]) continue;
            }
            const Live& live = live_[i];
            if (object.hidden || live.radius == 0) continue;
            if (!stays && live.block != current) continue;
            // Nothing is hit while the rider gets up from a crash.
            const int state = ride.GetState();
            if (
              (state == CRASH_A || state == CRASH_B || state == CRASH_C) && ride.GetFrames() < rules_.recover_frames
            ) continue;
            // Where it is: the ones that move have their own place (the position is 4096ths of a unit).
            const bool moves = live.moved;
            const int px = moves ? live.position[0] >> 12 : object.place[0];
            const int pz = moves ? live.position[2] >> 12 : object.place[2];
            const int y = moves ? live.position[1] >> 12 : ((object.place[1] << 12) + rises_[i]) >> 12;
            if (rider[1] < y - object.above || rider[1] > y + rules_.reach) continue;
            const bool high = rider[1] < y - object.below;
            const int dx = std::abs(rider[0] - px);
            if (dx > live.radius) continue;
            const int dz = std::abs(rider[2] - pz);
            if (dz > live.radius) continue;
            if (static_cast<int>(std::sqrt(static_cast<double>(dx * dx + dz * dz))) > live.radius) continue;
            hit_[i] = true;
            if (object.reactions[0] == ALONE) continue;
            // A fast hit gives the object the velocity of the rider (0x731b55).
            live_[i].hard = ride.GetSpeed() > rules_.fast_speed;
            live_[i].velocity_x = ride.GetVelocity().x;
            live_[i].velocity_z = ride.GetVelocity().z;
            live_[i].back = (ride.GetTrackHeading() & 0x800) != 0;
            Hit(ride, object, high);
        }
    }

    void SnowboardCourseObjects::Animate(const size_t object){
        const int counter = counters_[object] ++;
        frames_[object] = (counter >> balloons_.frame_shift) & balloons_.frame_mask;
        rises_[object] += BOB_SCALE * Rsin(counter << balloons_.bob_shift);
    }

    void SnowboardCourseObjects::Hit(SnowboardRide& ride, const Object& object, const bool high){
        const int speed = ride.GetSpeed();
        const int reaction = object.reactions[(high ? 1 : 0) + (speed > rules_.fast_speed ? FAST_REACTIONS : 0)];
        // A reaction of 0 stops the rider where it was.
        if (reaction == 0){
            ride.HitObject(-1, 0);
            return;
        }
        int state = reaction;
        float keep = 1;
        if (reaction == CRASH){
            if (ride.GetState() == TUMBLE) state = CRASH_B;
            else state = speed <= rules_.crash_speed ? CRASH_B : SIDE_HIT;
        }
        else if (reaction == SLOW_CRASH && !story_){
            state = CRASH_B;
            keep = rules_.slow_crash_factor;
        }
        if (state == SIDE_HIT){
            // The side hit is to the side of the block the rider is on.
            if (ride.GetCell() % ROW_CELLS >= RIGHT_CELLS) ++ state;
            keep *= 1.0f - (story_ ? rules_.story_side_factor : rules_.gold_saucer_side_factor);
        }
        ride.HitObject(state, keep);
    }

    void SnowboardCourseObjects::Move(const size_t index, const int current, const SnowboardRide& ride){
        const Object& object = objects_[index];
        const Motion& motion = motions_[object.motion];
        Live& live = live_[index];
        if (live.track == 0){
            if (hit_[index] && !IsBalloon(index)){
                // The code of the object sees the hit in the step after it (0x72e1c8 and the others).
                const bool hard = live.hard && motion.hard.Frames() != 0;
                if (hard || motion.soft.Frames() != 0){
                    live.track = hard ? 2 : 1;
                    live.frame = 0;
                    live.base_angles = live.angles;
                    live.base_position = live.position;
                }
            }
            else if (motion.period > 0){
                const int f = live.idle_frame ++ % motion.period;
                for (int i = 0; i < 3; ++ i){
                    live.angles[i] = object.angles[i] + motion.idle.angles[f * 3 + i];
                    live.position[i] = object.origin[i] + motion.idle.position[f * 3 + i];
                }
                live.moved = true;
                return;
            }
            if (live.track == 0 && motion.near_track.Frames() != 0 && !hit_[index]){
                // It starts when the rider is close enough, by the speed of the rider (0x730a08).
                const std::array<int, 3> rider = ride.GetUnits();
                const double dx = rider[0] - (object.origin[0] / ONE), dz = rider[2] - (object.origin[2] / ONE);
                if (std::sqrt(dx * dx + dz * dz) < motion.near_base + motion.near_speed * ride.GetSpeed()){
                    live.track = 3;
                    live.frame = 0;
                    live.base_angles = live.angles;
                    live.base_position = live.position;
                }
            }
            if (live.track == 0) return;
        }
        const int variant = live.track == 3 ? 3 : live.track == 1 ? 1
          : (live.back && motion.hard_back.Frames() != 0 ? 4 : 2);
        const Track& track = VariantTrack(motion, variant);
        if (live.frame >= static_cast<int>(track.Frames())){
            for (size_t k = 0; k + 1 < track.sounds.size(); k += 2)
                if (track.sounds[k] >= live.frame) sounds_.push_back(track.sounds[k + 1]);
            Spawn(index, variant, live.frame, true);
            there_[index] = false;
            return;
        }
        const int f = live.frame ++;
        for (size_t k = 0; k + 1 < track.sounds.size(); k += 2) if (track.sounds[k] == f) sounds_.push_back(track.sounds[k + 1]);
        Spawn(index, variant, f, false);
        if (!track.models.empty()) live.models = {track.models[f * 2], track.models[f * 2 + 1]};
        for (int i = 0; i < 3; ++ i){
            live.angles[i] = live.base_angles[i] + track.angles[f * 3 + i];
            float position = static_cast<float>(live.base_position[i] + track.position[f * 3 + i]);
            if (!track.by_x.empty()){
                position += live.velocity_x * track.by_x[f * 3 + i] + live.velocity_z * track.by_z[f * 3 + i];
            }
            live.position[i] = static_cast<int>(std::lround(position));
        }
        live.radius = track.radius[f];
        live.visible = track.visible[f] != 0;
        if (track.follows[f] != 0) live.block = current;
        live.moved = true;
    }

    Ogre::Matrix3 SnowboardCourseObjects::GetRotation(const size_t index) const{
        const Live& live = live_[index];
        // The turn of 0x66239e, about x, y and z, by rows: Rx * Ry * Rz.
        auto turn = [](const int angle, double& c, double& s){
            c = std::cos(angle * 2.0 * PI / TURN);
            s = std::sin(angle * 2.0 * PI / TURN);
        };
        double cx, sx, cy, sy, cz, sz;
        turn(live.angles[0], cx, sx);
        turn(live.angles[1], cy, sy);
        turn(live.angles[2], cz, sz);
        const Ogre::Matrix3 x(1, 0, 0, 0, cx, sx, 0, -sx, cx);
        const Ogre::Matrix3 y(cy, 0, -sy, 0, 1, 0, sy, 0, cy);
        const Ogre::Matrix3 z(cz, sz, 0, -sz, cz, 0, 0, 0, 1);
        Ogre::Matrix3 rotation = x * y * z;
        // The model may be scaled (0x731818): keep the scale it was made with.
        const Ogre::Vector3 row(objects_[index].rotation[0][0], objects_[index].rotation[0][1], objects_[index].rotation[0][2]);
        const float scale = row.length();
        if (scale > 0 && std::abs(scale - 1.0f) > 0.0001f) rotation = rotation * scale;
        return rotation;
    }

    Ogre::Vector3 SnowboardCourseObjects::GetPosition(const size_t index) const{
        const Live& live = live_[index];
        const Object& object = objects_[index];
        return object.position + Ogre::Vector3(
          static_cast<float>(live.position[0] - object.origin[0]), static_cast<float>(live.position[1] - object.origin[1]),
          static_cast<float>(live.position[2] - object.origin[2])
        ) / ONE;
    }
}

namespace VGears{

    const SnowboardCourseObjects::Track& SnowboardCourseObjects::VariantTrack(const Motion& motion, const int variant) const{
        switch (variant){
            case 1: return motion.soft;
            case 3: return motion.near_track;
            case 4: return motion.hard_back;
            default: return motion.hard;
        }
    }

    void SnowboardCourseObjects::MakePieces(){
        const size_t count = objects_.size();
        pieces_.assign(count, {});
        for (size_t i = 0; i < count; ++ i){
            if (objects_[i].motion < 0 || objects_[i].motion >= static_cast<int>(motions_.size())) continue;
            const Motion& motion = motions_[objects_[i].motion];
            for (int variant = 1; variant <= 4; ++ variant){
                const Track& track = VariantTrack(motion, variant);
                for (size_t k = 0; k < track.pieces.size(); ++ k){
                    const Piece& piece = track.pieces[k];
                    const Object& parent = objects_[i];
                    Object object;
                    object.block = parent.block;
                    object.persistent = parent.persistent;
                    object.models = piece.models;
                    object.angles = piece.angles;
                    for (int c = 0; c < 3; ++ c){
                        object.origin[c] = parent.origin[c] + piece.offset[c];
                        object.place[c] = parent.place[c] + (piece.offset[c] >> 12);
                    }
                    object.position = parent.position + Ogre::Vector3(
                      static_cast<float>(piece.offset[0]), static_cast<float>(piece.offset[1]), static_cast<float>(piece.offset[2])
                    ) / static_cast<float>(ONE);
                    object.drawn = parent.drawn;
                    object.rotation = parent.rotation;
                    object.hidden = true;
                    object.time_attack = parent.time_attack;
                    object.parent = static_cast<int>(i);
                    object.variant = variant;
                    object.piece = static_cast<int>(k);
                    pieces_[i].push_back(objects_.size());
                    objects_.push_back(object);
                }
            }
        }
        pieces_.resize(objects_.size());
    }

    void SnowboardCourseObjects::Spawn(const size_t index, const int variant, const int frame, const bool all){
        if (index >= pieces_.size()) return;
        for (const size_t p : pieces_[index]){
            const Object& piece = objects_[p];
            if (piece.variant != variant || live_[p].armed) continue;
            const Track& track = VariantTrack(motions_[objects_[index].motion], variant);
            if (!all && track.pieces[piece.piece].spawn > frame) continue;
            Live& live = live_[p];
            live.armed = true;
            live.frame = 0;
            live.block = live_[index].block;
            live.models = piece.models;
            for (int c = 0; c < 3; ++ c){
                live.base_position[c] = live_[index].base_position[c] + track.pieces[piece.piece].offset[c];
                live.base_angles[c] = piece.angles[c];
            }
            live.position = live.base_position;
            live.angles = live.base_angles;
            there_[p] = true;
        }
    }

    void SnowboardCourseObjects::MovePiece(const size_t index, const int current){
        const Object& object = objects_[index];
        Live& live = live_[index];
        if (!live.armed){
            there_[index] = false;
            return;
        }
        const Piece& piece = VariantTrack(motions_[objects_[object.parent].motion], object.variant).pieces[object.piece];
        const Track& track = piece.track;
        if (live.frame >= static_cast<int>(track.Frames())){
            there_[index] = false;
            return;
        }
        const int f = live.frame ++;
        for (int i = 0; i < 3; ++ i){
            live.angles[i] = live.base_angles[i] + track.angles[f * 3 + i];
            live.position[i] = live.base_position[i] + track.position[f * 3 + i];
        }
        live.visible = track.visible[f] != 0;
        if (!track.models.empty()) live.models = {track.models[f * 2], track.models[f * 2 + 1]};
        if (track.follows[f] != 0) live.block = current;
        live.moved = true;
    }
}

namespace VGears{

    std::vector<int> SnowboardCourseObjects::GetAllModels(const size_t index) const{
        const Object& object = objects_[index];
        std::vector<int> models;
        auto add = [&models](const int model){
            if (model != 0 && std::find(models.begin(), models.end(), model) == models.end()) models.push_back(model);
        };
        for (const int model : object.models) add(model);
        if (object.parent >= 0){
            const Motion& motion = motions_[objects_[object.parent].motion];
            for (const int model : VariantTrack(motion, object.variant).pieces[object.piece].track.models) add(model);
        }
        else if (object.motion >= 0 && object.motion < static_cast<int>(motions_.size())){
            const Motion& motion = motions_[object.motion];
            for (int variant = 1; variant <= 4; ++ variant)
                for (const int model : VariantTrack(motion, variant).models) add(model);
        }
        return models;
    }
}
