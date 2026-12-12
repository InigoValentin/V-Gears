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

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <map>
#include <sstream>
#include <stdexcept>
#include "installer/effects/SnowboardObjects.h"
#include "installer/effects/X86Machine.h"

namespace SnowboardObjects{

    namespace{

        /**
         * The code that is run: the setting of the tables of the course in the minigame, which reads which
         * version it is from STORY (1 for the story), the setting of the functions of the objects of that
         * version, and the making of the objects of a block (the block, counted over all the tracks).
         */
        const uint32_t MINIGAME = 0x917950;
        const uint32_t STORY = 0xdc9c44;
        const uint32_t COURSE_TABLES = 0x719120;
        const uint32_t SET_MODE = 0x72b530;
        const uint32_t MAKE_BLOCK = 0x72b5a3;
        /** Operands with the addresses of the functions that update (and draw) and clear the objects. */
        const uint32_t UPDATE_FUNCTION = 0x72b58f;
        const uint32_t CLEAR_FUNCTION = 0x72b59d;

        /** Functions replaced: the allocation of memory and the playing of sounds (both cdecl). */
        const uint32_t ALLOCATE = 0x65e6f0;
        const uint32_t SOUND = 0x736f40;
        const uint32_t OBJECT_SOUND = 0x71fd41;

        /** Operands of the update of each version: the objects, their size and how many there are. */
        struct VersionOperands{
            uint32_t objects;
            uint32_t size;
            uint32_t count;
            /** The part of the speed a side hit takes away. */
            uint32_t side_factor;
            /** The kind of the objects that give points, and the operand with the points by their number. */
            uint32_t points_kind;
            uint32_t points;
            /** Operands of their animation: the shift and the mask of the frame, the first model and the bob. */
            uint32_t frame_shift;
            uint32_t frame_mask;
            uint32_t first_model;
            uint32_t bob_shift;
        };
        const VersionOperands STORY_OPERANDS = {
          0x736996, 0x7369a9, 0x7369b3, 0x736eb9, 0x7326c3, 0x7326fe, 0x732738, 0x73273b, 0x73273e, 0x73274e
        };
        const VersionOperands GOLD_SAUCER_OPERANDS = {
          0x7316f5, 0x731708, 0x731712, 0x731c93, 0x72ded8, 0x72df68, 0x72dfa5, 0x72dfa8, 0x72dfab, 0x72dfd8
        };
        /** Operands with the numbers of the balloons that start the time attack and that speed the rider up. */
        const uint32_t TIME_ATTACK_NUMBER = 0x72df11;
        const uint32_t BOOST_NUMBER = 0x72df17;

        /** Operand with the colours of the vertices of the balloons by the low bits of their flags (0x728d79). */
        const uint32_t TINTS = 0x728ea2;
        const uint32_t TINT_COUNT = 16;

        /** Operands with the list of what is drawn and its length. */
        const uint32_t DRAWN = 0x72b421;
        const uint32_t DRAWN_COUNT = 0x72b417;
        const uint32_t DRAWN_SIZE = 0x4c;
        /** In an entry: the matrix (16 floats), then the model. */
        const uint32_t DRAWN_MODEL = 0x42;

        /** Operands of the hits (in 0x731669). */
        const uint32_t RECOVER_FRAMES = 0x731a38;
        const uint32_t REACH = 0x731a70;
        const uint32_t FAST_SPEED = 0x731b5e;
        const uint32_t CRASH_SPEED = 0x731c00;
        const uint32_t SLOW_CRASH_FACTOR = 0x731c31;

        /** Operands of the result of a race (in 0x71fb0e). */
        const uint32_t HITS_PER_POINT = 0x71fb1f;
        const uint32_t FORM_POINTS = 0x71fb26;
        const uint32_t PAR_TIMES = 0x71fb8d;
        const uint32_t TIME_POINTS = 0x71fb9c;
        const uint32_t BALLOON_POINTS = 0x71fbdb;
        const int COURSES = 3;

        /**
         * Offsets in the minigame: the time attack flag, the current block, whether the objects move, whether
         * this step draws, the position of the rider (floats) and the first block of each track (a pointer to
         * shorts).
         */
        const uint32_t MINIGAME_SIZE = 0x1000;
        const uint32_t TIME_ATTACK = 0x80;
        /** Whether the time runs (byte), and the course timed (word): the gates set them (0x72e8d9). */
        const uint32_t TIMING = 0x68;
        const uint32_t TIMED_COURSE = 0x7e;
        const uint32_t CURRENT_BLOCK = 0xec;
        const uint32_t MOVING = 0x6e;
        const uint32_t DRAWING = 0x270;
        const uint32_t RIDER_POSITION = 0x16c;
        const uint32_t RIDER_SPEED = 0x15c;
        const uint32_t TRACK_STARTS = 0x260;
        /** The frame that the update gets, which has the position of the block it draws in. */
        const uint32_t FRAME_SIZE = 0x600;

        /** Offsets in an object. */
        const uint32_t OBJECT_FLAGS = 0x0;
        const uint32_t OBJECT_BLOCK = 0x2;
        const uint32_t OBJECT_MODELS = 0x4;
        const uint32_t OBJECT_RADIUS = 0x14;
        const uint32_t OBJECT_ABOVE = 0x16;
        const uint32_t OBJECT_BELOW = 0x18;
        const uint32_t OBJECT_REACTIONS = 0x1a;
        const uint32_t OBJECT_POSITION = 0x26;
        const uint32_t OBJECT_KIND = 0x38;
        const uint32_t OBJECT_PARAMETERS = 0x3c;
        const uint32_t OBJECT_DRAW_FLAGS = 0x10;
        const uint32_t TINT_MASK = 0xf;
        const uint32_t OBJECT_ANGLES = 0x1e;
        const uint32_t OBJECT_LIMIT = 0x32;
        const uint32_t OBJECT_HIT = 0x1;
        const uint32_t OBJECT_VELOCITY_X = 0x7c;
        const uint32_t OBJECT_VELOCITY_Z = 0x80;
        const uint32_t OBJECT_BLINKS = 0x8a;
        const uint32_t OBJECT_BLINK_COUNT = 0x8c;
        /** In the minigame: the heading of the track under the rider (a word). */
        const uint32_t TRACK_HEADING = 0xf0;
        /** What the hits of the objects look at: a hard one has bit 2 and a light one only bit 1. */
        const uint8_t HIT_LIGHT = 1;
        const uint8_t HIT_HARD = 3;
        /** A velocity of the rider to see what it does to the objects, and the frames recorded at most. */
        const int PROBE_VELOCITY = 4096;
        const int MAX_TRACK = 400;
        const int NEAR_FAR = 4000;
        const size_t MAX_PIECES = 16;
        const int NEAR_SPEED_A = 0x100;
        const int NEAR_SPEED_B = 0x300;
        const int MAX_IDLE = 512;
        const int MAX_PERIOD = 256;
        /** The bytes that tell which blocks have their objects (one for each block). */
        const uint32_t STORY_MADE = 0xdcd790;
        const uint32_t GOLD_SAUCER_MADE = 0xdcc300;
        const uint32_t OBJECT_COUNTER = 0x84;
        const uint32_t OBJECT_BLINK = 0x8a;
        const uint8_t ACTIVE = 1;
        const uint8_t PERSISTENT = 2;
        const uint16_t HIDDEN = 0xffff;
        const uint32_t POSITION_SHIFT = 12;
        /** A place for the rider far from everything, so that nothing is hit. */
        const float FAR = 1.0e9f;

        const uint32_t HEAP = X86Machine::SCRATCH + 0x1000;
        const uint32_t HEAP_END = X86Machine::SCRATCH + X86Machine::SCRATCH_SIZE;
        const int MAX_BLOCKS = 4096;
        const uint32_t MAX_OBJECTS = 256;

        uint8_t ExeByte(const ExeImage& exe, const uint32_t address){return exe.ReadDword(address) & 0xff;}

        uint16_t ExeWord(const ExeImage& exe, const uint32_t address){return exe.ReadDword(address) & 0xffff;}

        float ReadFloat(const ExeImage& exe, const uint32_t address){
            const uint32_t bits = exe.ReadDword(address);
            float value = 0;
            std::memcpy(&value, &bits, sizeof(value));
            return value;
        }

        /** Runs the code of the objects of one version. */
        class Recorder{

            public:

                Recorder(const ExeImage& exe, const bool story, const bool time_attack):
                  exe_(exe), machine_(exe), operands_(story ? STORY_OPERANDS : GOLD_SAUCER_OPERANDS), story_(story)
                {
                    machine_.Replace(ALLOCATE, [this](){return Allocate(machine_.GetArgument(0));});
                    machine_.Replace(SOUND, [](){return 0u;});
                    machine_.Replace(OBJECT_SOUND, [this](){
                        // The number of the sound, with the frame of the recording it is in.
                        heard_.push_back(play_frame_);
                        heard_.push_back(static_cast<int>(machine_.GetArgument(1)));
                        return 0u;
                    });
                    minigame_ = Allocate(MINIGAME_SIZE);
                    frame_ = Allocate(FRAME_SIZE);
                    machine_.WriteDword(MINIGAME, minigame_);
                    machine_.WriteDword(STORY, story ? 1 : 0);
                    machine_.WriteWord(minigame_ + TIME_ATTACK, time_attack ? 1 : 0);
                    machine_.WriteDword(minigame_ + DRAWING, 1);
                    for (uint32_t i = 0; i < 3; ++ i) machine_.WriteFloat(minigame_ + RIDER_POSITION + i * 4, FAR);
                    machine_.Call(COURSE_TABLES);
                    machine_.Call(SET_MODE);
                    objects_ = exe.ReadDword(operands_.objects);
                    object_size_ = exe.ReadDword(operands_.size);
                    object_count_ = ExeByte(exe, operands_.count);
                    if (object_size_ <= OBJECT_BLINK || object_count_ == 0 || object_count_ > MAX_OBJECTS)
                        throw std::runtime_error("ff7.exe doesn't keep the snowboard objects as expected");
                }

                /** The first block of a track, counted over all the tracks. */
                int TrackStart(const int track){
                    return static_cast<int16_t>(
                      machine_.ReadWord(machine_.ReadDword(minigame_ + TRACK_STARTS) + track * 2)
                    );
                }

                /** Makes the objects of a block, with the memory of the objects as it is when the game starts. */
                void Make(const int block){
                    for (uint32_t i = 0; i < object_count_ * object_size_; ++ i) machine_.WriteByte(objects_ + i, 0);
                    machine_.WriteByte((story_ ? STORY_MADE : GOLD_SAUCER_MADE) + block, 0);
                    machine_.Call(machine_.ReadDword(exe_.ReadDword(CLEAR_FUNCTION)));
                    machine_.WriteWord(minigame_ + CURRENT_BLOCK, block);
                    machine_.WriteByte(minigame_ + TIMING, 0);
                    machine_.WriteWord(minigame_ + TIMED_COURSE, 0);
                    machine_.Call(MAKE_BLOCK, {static_cast<uint32_t>(block)});
                }

                /** Makes the objects of a block. */
                std::vector<Object> Block(const int block){
                    Make(block);
                    // The update draws them, with the block at 0, so that they are drawn where they are. They
                    // don't move, and none is left behind as if the rider had passed its block.
                    machine_.WriteByte(minigame_ + MOVING, 0);
                    machine_.WriteWord(minigame_ + CURRENT_BLOCK, 0);
                    machine_.WriteWord(exe_.ReadDword(DRAWN_COUNT), 0);
                    machine_.Call(machine_.ReadDword(exe_.ReadDword(UPDATE_FUNCTION)), {frame_});
                    const uint32_t drawn = exe_.ReadDword(DRAWN);
                    const uint32_t drawn_count = machine_.ReadWord(exe_.ReadDword(DRAWN_COUNT));
                    uint32_t next = 0;
                    std::vector<Object> objects;
                    std::vector<size_t> slot_for_sound;
                    slots_.clear();
                    for (uint32_t slot = 0; slot < object_count_; ++ slot){
                        const uint32_t o = objects_ + slot * object_size_;
                        const uint8_t flags = machine_.ReadByte(o + OBJECT_FLAGS);
                        if ((flags & ACTIVE) == 0) continue;
                        slots_.push_back(o);
                        Object object;
                        for (uint32_t i = 0; i < 3; ++ i){
                            object.origin[i] = static_cast<int32_t>(machine_.ReadDword(o + OBJECT_POSITION + i * 4));
                            object.angles[i] = static_cast<int16_t>(machine_.ReadWord(o + OBJECT_ANGLES + i * 2));
                        }
                        object.limit = static_cast<int32_t>(machine_.ReadDword(o + OBJECT_LIMIT));
                        object.block = static_cast<int16_t>(machine_.ReadWord(o + OBJECT_BLOCK));
                        object.persistent = (flags & PERSISTENT) != 0;
                        for (uint32_t i = 0; i < 2; ++ i)
                            object.models[i] = static_cast<int16_t>(machine_.ReadWord(o + OBJECT_MODELS + i * 2));
                        for (uint32_t i = 0; i < 3; ++ i){
                            object.place[i] = static_cast<int32_t>(machine_.ReadDword(o + OBJECT_POSITION + i * 4))
                              >> POSITION_SHIFT;
                        }
                        object.radius = static_cast<int16_t>(machine_.ReadWord(o + OBJECT_RADIUS));
                        object.above = static_cast<int16_t>(machine_.ReadWord(o + OBJECT_ABOVE));
                        object.below = static_cast<int16_t>(machine_.ReadWord(o + OBJECT_BELOW));
                        for (uint32_t i = 0; i < 4; ++ i) object.reactions[i] = machine_.ReadByte(o + OBJECT_REACTIONS + i);
                        object.kind = machine_.ReadDword(o + OBJECT_KIND);
                        for (uint32_t i = 0; i < 4; ++ i)
                            object.parameters[i] = machine_.ReadDword(o + OBJECT_PARAMETERS + i * 4);
                        const uint16_t blink = machine_.ReadWord(o + OBJECT_BLINK);
                        object.hidden = blink == HIDDEN;
                        object.counter = static_cast<int16_t>(machine_.ReadWord(o + OBJECT_COUNTER));
                        object.tint = machine_.ReadDword(o + OBJECT_DRAW_FLAGS) & TINT_MASK;
                        // The update skips the hidden ones, and blinks the others every other frame.
                        if (blink != 0 && !object.hidden)
                            throw std::runtime_error("A snowboard object blinks when it is made");
                        if (!object.hidden && object.models[0] != 0){
                            if (next >= drawn_count) throw std::runtime_error("ff7.exe doesn't draw the snowboard objects as expected");
                            const uint32_t entry = drawn + next * DRAWN_SIZE;
                            if (static_cast<int16_t>(machine_.ReadWord(entry + DRAWN_MODEL)) != object.models[0])
                                throw std::runtime_error("ff7.exe doesn't draw the snowboard objects as expected");
                            for (uint32_t row = 0; row < 3; ++ row){
                                for (uint32_t column = 0; column < 3; ++ column)
                                    object.rotation[row * 3 + column] = machine_.ReadFloat(entry + (row * 4 + column) * 4);
                                object.position[row] = machine_.ReadFloat(entry + (12 + row) * 4);
                            }
                            object.drawn = true;
                            next += object.models[1] != 0 ? 2 : 1;
                        }
                        if (object.kind == operands_.points_kind){
                            const uint32_t number = object.parameters[0];
                            if (!story_ && number == ExeByte(exe_, TIME_ATTACK_NUMBER)) object.special = "time_attack";
                            else if (!story_ && number == ExeByte(exe_, BOOST_NUMBER)) object.special = "boost";
                            else if (number < 0x100){
                                object.points = static_cast<int16_t>(
                                  ExeWord(exe_, exe_.ReadDword(operands_.points) + number * 2)
                                );
                            }
                        }
                        objects.push_back(object);
                        if (object.kind == operands_.points_kind) slot_for_sound.push_back(objects.size() - 1);
                    }
                    if (motions_enabled_){
                        FindMotions(block, objects);
                        // The sound of a balloon taken, as it makes it when it is hit.
                        for (const size_t index : slot_for_sound){
                            Object& balloon = objects[index];
                            const std::pair<int, int> key(static_cast<int>(balloon.parameters[0]), balloon.models[0]);
                            auto found = balloon_sounds_.find(key);
                            if (found == balloon_sounds_.end()){
                                Play(block, index, HIT_LIGHT, 0, 0, 0, 4);
                                found = balloon_sounds_.emplace(key, last_sounds_.size() >= 2 ? last_sounds_[1] : 0).first;
                            }
                            balloon.sound = found->second;
                        }
                    }
                    return objects;
                }

                /** Whether the objects that move are recorded: only for the courses that are kept. */
                void RecordMotions(std::vector<Motion>* motions){
                    motions_ = motions;
                    motions_enabled_ = motions != nullptr;
                }

                /** The course whose time the last block made starts, 0 for none. */
                int Gate() const{return gate_;}

            private:

                /**
                 * Runs the objects of a block for some frames and records one of them.
                 *
                 * @param block The block.
                 * @param index The object, among the ones the block makes.
                 * @param hit What its hit flags are at the start (0 for none, HIT_LIGHT, HIT_HARD).
                 * @param velocity_x The velocity of the rider that a hard hit hands to the object, across and along.
                 * @param velocity_z Along.
                 * @param heading The heading of the track under the rider.
                 * @param frames The most frames to record.
                 * @return What the object does until it goes away, empty if the code fails.
                 */
                Track Play(
                  const int block, const size_t index, const uint8_t hit, const int velocity_x, const int velocity_z,
                  const int heading, const int frames, const bool keep = false
                ){
                    Track track;
                    heard_.clear();
                    last_sounds_.clear();
                    try{
                        Make(block);
                        if (index >= slots_.size()) return track;
                        const uint32_t o = slots_[index];
                        if ((machine_.ReadByte(o + OBJECT_FLAGS) & ACTIVE) == 0) return track;
                        machine_.WriteByte(minigame_ + MOVING, 1);
                        machine_.WriteWord(minigame_ + CURRENT_BLOCK, 0);
                        machine_.WriteWord(minigame_ + TRACK_HEADING, static_cast<uint16_t>(heading));
                        // The rider is where the object is, so that nothing is too far from it to move.
                        int start[3], angles[3];
                        for (uint32_t i = 0; i < 3; ++ i){
                            start[i] = static_cast<int32_t>(machine_.ReadDword(o + OBJECT_POSITION + i * 4));
                            angles[i] = static_cast<int16_t>(machine_.ReadWord(o + OBJECT_ANGLES + i * 2));
                            machine_.WriteFloat(
                              minigame_ + RIDER_POSITION + i * 4,
                              static_cast<float>(start[i] + (i == 0 ? rider_dx_ : i == 2 ? rider_dz_ : 0))
                            );
                        }
                        machine_.WriteWord(minigame_ + RIDER_SPEED, static_cast<uint16_t>(rider_speed_));
                        const int home = static_cast<int16_t>(machine_.ReadWord(o + OBJECT_BLOCK));
                        if (hit != 0){
                            machine_.WriteByte(o + OBJECT_HIT, hit);
                            machine_.WriteDword(o + OBJECT_VELOCITY_X, static_cast<uint32_t>(velocity_x));
                            machine_.WriteDword(o + OBJECT_VELOCITY_Z, static_cast<uint32_t>(velocity_z));
                        }
                        int first_models[2];
                        for (uint32_t i = 0; i < 2; ++ i)
                            first_models[i] = static_cast<int16_t>(machine_.ReadWord(o + OBJECT_MODELS + i * 2));
                        // The objects that are there now are not pieces of this one.
                        std::vector<uint32_t> known;
                        for (uint32_t slot = 0; slot < object_count_; ++ slot){
                            const uint32_t a = objects_ + slot * object_size_;
                            if ((machine_.ReadByte(a + OBJECT_FLAGS) & ACTIVE) != 0) known.push_back(a);
                        }
                        struct Child{
                            uint32_t address;
                            int home;
                            int position[3];
                            int angles[3];
                            Piece piece;
                            bool alive;
                        };
                        std::vector<Child> children;
                        bool alive = true;
                        bool changed_models = false;
                        for (int frame = 0; frame < frames; ++ frame){
                            machine_.WriteWord(exe_.ReadDword(DRAWN_COUNT), 0);
                            play_frame_ = static_cast<int>(track.Frames());
                            machine_.Call(machine_.ReadDword(exe_.ReadDword(UPDATE_FUNCTION)), {frame_});
                            if (alive){
                                for (const int heard : heard_) track.sounds.push_back(heard);
                                last_sounds_.insert(last_sounds_.end(), heard_.begin(), heard_.end());
                            }
                            else for (const int heard : heard_) last_sounds_.push_back(heard);
                            heard_.clear();
                            if (alive && (machine_.ReadByte(o + OBJECT_FLAGS) & ACTIVE) == 0){
                                if (keep) return Track();
                                alive = false;
                            }
                            if (alive){
                                for (uint32_t i = 0; i < 3; ++ i){
                                    track.angles.push_back(
                                      static_cast<int16_t>(machine_.ReadWord(o + OBJECT_ANGLES + i * 2) - angles[i])
                                    );
                                    track.position.push_back(
                                      static_cast<int32_t>(machine_.ReadDword(o + OBJECT_POSITION + i * 4)) - start[i]
                                    );
                                }
                                track.radius.push_back(static_cast<int16_t>(machine_.ReadWord(o + OBJECT_RADIUS)));
                                track.follows.push_back(static_cast<int16_t>(machine_.ReadWord(o + OBJECT_BLOCK)) != home);
                                // The update skips drawing the odd frames of the ones that blink (0x7317c0).
                                track.visible.push_back(
                                  !(machine_.ReadWord(o + OBJECT_BLINKS) != 0 && (machine_.ReadWord(o + OBJECT_BLINK_COUNT) & 1))
                                );
                                for (uint32_t i = 0; i < 2; ++ i){
                                    const int model = static_cast<int16_t>(machine_.ReadWord(o + OBJECT_MODELS + i * 2));
                                    track.models.push_back(model);
                                    if (model != first_models[i]) changed_models = true;
                                }
                            }
                            if (!keep){
                                // The objects it makes: pieces, with a track of their own.
                                for (uint32_t slot = 0; slot < object_count_; ++ slot){
                                    const uint32_t a = objects_ + slot * object_size_;
                                    if (a == o || (machine_.ReadByte(a + OBJECT_FLAGS) & ACTIVE) == 0) continue;
                                    bool seen = false;
                                    for (const uint32_t k : known) if (k == a) seen = true;
                                    for (const Child& c : children) if (c.address == a) seen = true;
                                    if (seen || children.size() >= MAX_PIECES) continue;
                                    Child child;
                                    child.address = a;
                                    child.home = static_cast<int16_t>(machine_.ReadWord(a + OBJECT_BLOCK));
                                    for (uint32_t i = 0; i < 3; ++ i){
                                        child.position[i] = static_cast<int32_t>(machine_.ReadDword(a + OBJECT_POSITION + i * 4));
                                        child.angles[i] = static_cast<int16_t>(machine_.ReadWord(a + OBJECT_ANGLES + i * 2));
                                        child.piece.angles[i] = child.angles[i];
                                        child.piece.offset[i] = child.position[i] - start[i];
                                    }
                                    for (uint32_t i = 0; i < 2; ++ i)
                                        child.piece.models[i] = static_cast<int16_t>(machine_.ReadWord(a + OBJECT_MODELS + i * 2));
                                    child.piece.spawn = static_cast<int>(track.Frames()) - (alive ? 1 : 0);
                                    child.alive = true;
                                    children.push_back(child);
                                }
                                for (Child& c : children){
                                    if (!c.alive) continue;
                                    const uint32_t a = c.address;
                                    if ((machine_.ReadByte(a + OBJECT_FLAGS) & ACTIVE) == 0){
                                        c.alive = false;
                                        continue;
                                    }
                                    Track& t = c.piece.track;
                                    for (uint32_t i = 0; i < 3; ++ i){
                                        t.angles.push_back(
                                          static_cast<int16_t>(machine_.ReadWord(a + OBJECT_ANGLES + i * 2) - c.angles[i])
                                        );
                                        t.position.push_back(
                                          static_cast<int32_t>(machine_.ReadDword(a + OBJECT_POSITION + i * 4)) - c.position[i]
                                        );
                                    }
                                    t.radius.push_back(static_cast<int16_t>(machine_.ReadWord(a + OBJECT_RADIUS)));
                                    t.follows.push_back(static_cast<int16_t>(machine_.ReadWord(a + OBJECT_BLOCK)) != c.home);
                                    t.visible.push_back(
                                      !(machine_.ReadWord(a + OBJECT_BLINKS) != 0 && (machine_.ReadWord(a + OBJECT_BLINK_COUNT) & 1))
                                    );
                                    for (uint32_t i = 0; i < 2; ++ i)
                                        t.models.push_back(static_cast<int16_t>(machine_.ReadWord(a + OBJECT_MODELS + i * 2)));
                                }
                            }
                            bool going = alive;
                            for (const Child& c : children) if (c.alive) going = true;
                            if (!going) break;
                        }
                        if (alive) return keep ? track : Track();
                        if (!changed_models) track.models.clear();
                        for (Child& c : children){
                            if (c.piece.track.Frames() == 0) continue;
                            track.pieces.push_back(c.piece);
                        }
                        return track;
                    }
                    catch (const std::exception&){
                        return Track();
                    }
                    // It didn't go away: what is wanted is the first frames, or nothing.
                    return keep ? track : Track();
                }

                /** The part of a track that repeats, or 0 if it doesn't repeat; and whether it moves at all. */
                static int Period(const Track& track, bool& moves){
                    const int frames = static_cast<int>(track.Frames());
                    moves = false;
                    for (int f = 0; f < frames * 3; ++ f) if (track.angles[f] != 0 || track.position[f] != 0) moves = true;
                    if (!moves) return 0;
                    for (int period = 1; period <= MAX_PERIOD && period * 2 <= frames; ++ period){
                        bool same = true;
                        for (int f = 0; f + period < frames && same; ++ f){
                            for (int i = 0; i < 3; ++ i){
                                const int a = track.angles[f * 3 + i], b = track.angles[(f + period) * 3 + i];
                                if (((a - b) & 0xfff) != 0 || track.position[f * 3 + i] != track.position[(f + period) * 3 + i])
                                    same = false;
                            }
                            if (track.radius[f] != track.radius[f + period]) same = false;
                        }
                        if (same) return period;
                    }
                    return 0;
                }

                int rider_dx_ = 0, rider_dz_ = 0, rider_speed_ = 0;
                int play_frame_ = 0;
                std::vector<int> heard_;
                std::vector<int> last_sounds_;
                std::map<std::pair<int, int>, int> balloon_sounds_;

                /** Finds out how each kind of object of a block moves, once for each kind. */
                void FindMotions(const int block, std::vector<Object>& objects){
                    for (size_t index = 0; index < objects.size(); ++ index){
                        Object& object = objects[index];
                        if (object.kind == operands_.points_kind || object.hidden || object.kind == 0) continue;
                        const int parameter = object.parameters[0] < 0x100 ? static_cast<int>(object.parameters[0]) : -1;
                        int found = -1;
                        for (size_t m = 0; m < motions_->size(); ++ m){
                            const Motion& motion = (*motions_)[m];
                            if (motion.kind == object.kind && motion.model == object.models[0] && motion.parameter == parameter)
                                found = static_cast<int>(m);
                        }
                        if (found < 0){
                            Motion motion = Measure(block, index, object, parameter);
                            motions_->push_back(motion);
                            found = static_cast<int>(motions_->size()) - 1;
                        }
                        const Motion& motion = (*motions_)[found];
                        const bool used = motion.hard.Frames() != 0 || motion.soft.Frames() != 0 || motion.period != 0;
                        if (used) object.motion = found;
                    }
                }

                /** Records what an object does by itself and when it is hit. */
                Motion Measure(const int block, const size_t index, const Object& object, const int parameter){
                    Motion motion;
                    motion.kind = object.kind;
                    motion.model = object.models[0];
                    motion.parameter = parameter;
                    const int probe = PROBE_VELOCITY;
                    // By itself, once with the objects as they are made and once to see that it repeats.
                    motion.soft = Play(block, index, HIT_LIGHT, 0, 0, 0, MAX_TRACK);
                    Track hard = Play(block, index, HIT_HARD, 0, 0, 0, MAX_TRACK);
                    Track across = Play(block, index, HIT_HARD, probe, 0, 0, MAX_TRACK);
                    Track along = Play(block, index, HIT_HARD, 0, probe, 0, MAX_TRACK);
                    Track both = Play(block, index, HIT_HARD, 2 * probe, 3 * probe, 0, MAX_TRACK);
                    Track back = Play(block, index, HIT_HARD, 0, 0, 0x800, MAX_TRACK);
                    const size_t frames = hard.Frames();
                    bool linear = frames != 0 && across.Frames() == frames && along.Frames() == frames
                      && both.Frames() == frames;
                    if (linear){
                        hard.by_x.resize(frames * 3);
                        hard.by_z.resize(frames * 3);
                        for (size_t i = 0; i < frames * 3; ++ i){
                            hard.by_x[i] = static_cast<float>(across.position[i] - hard.position[i]) / probe;
                            hard.by_z[i] = static_cast<float>(along.position[i] - hard.position[i]) / probe;
                            // The velocity is only added: twice and three times it must give what it should.
                            const float expected = hard.position[i] + 2 * hard.by_x[i] * probe + 3 * hard.by_z[i] * probe;
                            if (std::abs(both.position[i] - expected) > 8) linear = false;
                        }
                    }
                    if (linear){
                        motion.hard = hard;
                        if (back.Frames() == frames && (back.angles != hard.angles || back.position != hard.position))
                            motion.hard_back = back;
                    }
                    // It repeats by itself, or it does nothing by itself.
                    Track again = Play(block, index, 0, 0, 0, 0, MAX_IDLE + 1, true);
                    bool moves = false;
                    const int period = again.Frames() > 0 ? Period(again, moves) : 0;
                    if (moves && period > 0){
                        motion.period = period;
                        motion.idle = again;
                        const size_t keep = static_cast<size_t>(period);
                        motion.idle.angles.resize(keep * 3);
                        motion.idle.position.resize(keep * 3);
                        motion.idle.radius.resize(keep);
                        motion.idle.follows.resize(keep);
                        motion.idle.visible.resize(keep);
                    }
                    MeasureNear(block, index, motion);
                    return motion;
                }

                /** Whether the object moves in the first frames with the rider where the offset puts it. */
                bool Starts(const int block, const size_t index, const int distance, const int speed, const bool along_z){
                    rider_dx_ = along_z ? 0 : distance * 4096;
                    rider_dz_ = along_z ? distance * 4096 : 0;
                    rider_speed_ = speed;
                    const Track t = Play(block, index, 0, 0, 0, 0, 3, true);
                    rider_dx_ = rider_dz_ = rider_speed_ = 0;
                    for (size_t i = 0; i < t.angles.size(); ++ i) if (t.angles[i] != 0 || t.position[i] != 0) return true;
                    return false;
                }

                /** The distance (units) under which the object starts to move, 0 if it never does. */
                int StartDistance(const int block, const size_t index, const int speed, const bool along_z){
                    if (!Starts(block, index, 0, speed, along_z) || Starts(block, index, NEAR_FAR, speed, along_z)) return -1;
                    int low = 0, high = NEAR_FAR;
                    while (high - low > 1){
                        const int middle = (low + high) / 2;
                        if (Starts(block, index, middle, speed, along_z)) low = middle;
                        else high = middle;
                    }
                    return high;
                }

                /**
                 * An object that stays still until the rider comes close, and then moves: its distance depends
                 * on the speed of the rider (0x730a08), and what it does after that doesn't.
                 */
                void MeasureNear(const int block, const size_t index, Motion& motion){
                    const int slow = StartDistance(block, index, 0, false);
                    if (slow < 0) return;
                    const int middle = StartDistance(block, index, NEAR_SPEED_A, false);
                    const int fast = StartDistance(block, index, NEAR_SPEED_B, false);
                    if (middle < 0 || fast < 0) return;
                    // The same on every side, and the distance grows by the speed.
                    if (std::abs(StartDistance(block, index, NEAR_SPEED_B, true) - fast) > 2) return;
                    const float per_speed = static_cast<float>(fast - slow) / NEAR_SPEED_B;
                    if (std::abs(slow + per_speed * NEAR_SPEED_A - middle) > 3) return;
                    // What it does is the same at any speed.
                    rider_speed_ = 0;
                    const Track near_slow = Play(block, index, 0, 0, 0, 0, MAX_TRACK);
                    rider_speed_ = NEAR_SPEED_B;
                    const Track near_fast = Play(block, index, 0, 0, 0, 0, MAX_TRACK);
                    rider_speed_ = 0;
                    if (near_slow.Frames() == 0 || near_slow.angles != near_fast.angles || near_slow.position != near_fast.position)
                        return;
                    motion.near_track = near_slow;
                    motion.near_base = static_cast<float>(slow);
                    motion.near_speed = per_speed;
                }

                uint32_t Allocate(const uint32_t bytes){
                    const uint32_t size = (bytes + 15u) & ~15u;
                    if (heap_ + size > HEAP_END) throw std::runtime_error("The snowboard objects need too much memory");
                    const uint32_t address = heap_;
                    heap_ += size;
                    for (uint32_t i = 0; i < size; ++ i) machine_.WriteByte(address + i, 0);
                    return address;
                }

                const ExeImage& exe_;
                X86Machine machine_;
                const VersionOperands operands_;
                const bool story_;
                uint32_t heap_ = HEAP;
                uint32_t minigame_ = 0;
                uint32_t frame_ = 0;
                uint32_t objects_ = 0;
                uint32_t object_size_ = 0;
                uint32_t object_count_ = 0;
                int gate_ = 0;
                std::vector<uint32_t> slots_;
                std::vector<Motion>* motions_ = nullptr;
                bool motions_enabled_ = false;
        };

        Course ReadCourse(
          const ExeImage& exe, const bool story, const std::vector<int>& blocks, const std::vector<std::string>& textures
        ){
            Recorder recorder(exe, story, false);
            Recorder time_attack(exe, story, true);
            Course course;
            recorder.RecordMotions(&course.motions);
            const VersionOperands& operands = story ? STORY_OPERANDS : GOLD_SAUCER_OPERANDS;
            course.balloons.kind = operands.points_kind;
            course.balloons.first_model = static_cast<int32_t>(exe.ReadDword(operands.first_model));
            course.balloons.frame_shift = ExeByte(exe, operands.frame_shift);
            course.balloons.frame_mask = ExeByte(exe, operands.frame_mask);
            course.balloons.bob_shift = ExeByte(exe, operands.bob_shift);
            // Only the balloons of the Gold Saucer change their texture.
            if (!story) course.balloons.textures = textures;
            const uint32_t tints = exe.ReadDword(TINTS);
            for (uint32_t i = 0; i < TINT_COUNT; ++ i) course.balloons.tints.push_back(exe.ReadDword(tints + i * 4));
            for (size_t track = 0; track < blocks.size(); ++ track){
                const int start = recorder.TrackStart(static_cast<int>(track));
                if (start < 0 || start + blocks[track] > MAX_BLOCKS)
                    throw std::runtime_error("ff7.exe doesn't number the snowboard blocks as expected");
                course.track_starts.push_back(start);
                for (int block = start; block < start + blocks[track]; ++ block){
                    std::vector<Object> objects = recorder.Block(block);
                    if (recorder.Gate() != 0) course.gates.emplace_back(block, recorder.Gate());
                    const std::vector<Object> kept = story ? std::vector<Object>() : time_attack.Block(block);
                    for (Object& object : objects){
                        // The time attack makes the objects it keeps in the same way.
                        object.time_attack = story;
                        for (const Object& other : kept){
                            if (other.kind == object.kind && other.place == object.place && other.models == object.models)
                                object.time_attack = true;
                        }
                        course.objects.push_back(object);
                    }
                }
            }
            return course;
        }

        void WriteNumber(std::ostringstream& out, const float value){
            const float rounded = std::round(value * 10000.0f) / 10000.0f;
            out << (rounded == 0 ? 0.0f : rounded);
        }

        template<typename T>
        void WriteList(std::ostringstream& out, const char* name, const std::vector<T>& values){
            out << name << " = {";
            for (size_t i = 0; i < values.size(); ++ i) out << (i > 0 ? "," : "") << values[i];
            out << "}";
        }

        void WriteTrack(std::ostringstream& out, const char* name, const Track& track){
            if (track.Frames() == 0) return;
            out << ", " << name << " = {";
            WriteList(out, "angles", track.angles);
            out << ", ";
            WriteList(out, "position", track.position);
            out << ", ";
            WriteList(out, "radius", track.radius);
            out << ", ";
            WriteList(out, "follows", track.follows);
            out << ", ";
            WriteList(out, "visible", track.visible);
            if (!track.by_x.empty()){
                std::vector<float> by_x, by_z;
                for (const float v : track.by_x) by_x.push_back(std::round(v * 10000.0f) / 10000.0f);
                for (const float v : track.by_z) by_z.push_back(std::round(v * 10000.0f) / 10000.0f);
                out << ", ";
                WriteList(out, "by_x", by_x);
                out << ", ";
                WriteList(out, "by_z", by_z);
            }
            if (!track.models.empty()){
                out << ", ";
                WriteList(out, "models", track.models);
            }
            if (!track.sounds.empty()){
                out << ", ";
                WriteList(out, "sounds", track.sounds);
            }
            if (!track.pieces.empty()){
                out << ", pieces = {";
                for (size_t i = 0; i < track.pieces.size(); ++ i){
                    const Piece& piece = track.pieces[i];
                    out << (i > 0 ? ", " : "") << "{spawn = " << piece.spawn << ", models = {" << piece.models[0] << ", "
                      << piece.models[1] << "}, angles = {" << piece.angles[0] << ", " << piece.angles[1] << ", "
                      << piece.angles[2] << "}, offset = {" << piece.offset[0] << ", " << piece.offset[1] << ", "
                      << piece.offset[2] << "}";
                    WriteTrack(out, "track", piece.track);
                    out << "}";
                }
                out << "}";
            }
            out << "}";
        }

        void WriteCourse(std::ostringstream& out, const char* name, const Course& course){
            out << "    " << name << " = {\n        track_starts = {";
            for (size_t i = 0; i < course.track_starts.size(); ++ i) out << (i > 0 ? ", " : "") << course.track_starts[i];
            out << "},\n        objects = {\n";
            for (const Object& o : course.objects){
                out << "            {block = " << o.block << ", models = {" << o.models[0] << ", " << o.models[1]
                  << "}, place = {" << o.place[0] << ", " << o.place[1] << ", " << o.place[2] << "}, radius = "
                  << o.radius << ", above = " << o.above << ", below = " << o.below << ", reactions = {"
                  << o.reactions[0] << ", " << o.reactions[1] << ", " << o.reactions[2] << ", " << o.reactions[3]
                  << "}, origin = {" << o.origin[0] << ", " << o.origin[1] << ", " << o.origin[2] << "}, angles = {"
                  << o.angles[0] << ", " << o.angles[1] << ", " << o.angles[2] << "}, kind = 0x" << std::hex << o.kind
                  << std::dec << ", parameters = {";
                for (size_t i = 0; i < o.parameters.size(); ++ i)
                    out << (i > 0 ? ", " : "") << static_cast<int32_t>(o.parameters[i]);
                out << "}";
                if (o.motion >= 0) out << ", motion = " << o.motion + 1;
                if (o.persistent) out << ", persistent = true";
                if (o.hidden) out << ", hidden = true";
                if (o.counter != 0) out << ", counter = " << o.counter;
                if (o.kind == course.balloons.kind) out << ", tint = " << o.tint;
                if (o.time_attack) out << ", time_attack = true";
                if (o.points != 0) out << ", points = " << o.points;
                if (o.sound != 0) out << ", sound = " << o.sound;
                if (!o.special.empty()) out << ", special = \"" << o.special << "\"";
                if (o.drawn){
                    out << ", rotation = {";
                    for (size_t i = 0; i < o.rotation.size(); ++ i){
                        if (i > 0) out << ", ";
                        WriteNumber(out, o.rotation[i]);
                    }
                    out << "}, position = {";
                    for (size_t i = 0; i < o.position.size(); ++ i){
                        if (i > 0) out << ", ";
                        WriteNumber(out, o.position[i]);
                    }
                    out << "}";
                }
                out << "},\n";
            }
            const Balloons& b = course.balloons;
            out << "        },\n        balloons = {kind = 0x" << std::hex << b.kind << std::dec << ", first_model = "
              << b.first_model << ", frame_shift = " << b.frame_shift << ", frame_mask = " << b.frame_mask
              << ", bob_shift = " << b.bob_shift << ", textures = {";
            for (size_t i = 0; i < b.textures.size(); ++ i) out << (i > 0 ? ", " : "") << "\"" << b.textures[i] << "\"";
            out << "}, tints = {";
            for (size_t i = 0; i < b.tints.size(); ++ i) out << (i > 0 ? ", " : "") << "0x" << std::hex << b.tints[i] << std::dec;
            out << "}},\n        motions = {\n";
            for (const Motion& m : course.motions){
                out << "            {kind = 0x" << std::hex << m.kind << std::dec << ", period = " << m.period;
                WriteTrack(out, "idle", m.idle);
                WriteTrack(out, "soft", m.soft);
                WriteTrack(out, "hard", m.hard);
                WriteTrack(out, "hard_back", m.hard_back);
                if (m.near_track.Frames() != 0){
                    WriteTrack(out, "near", m.near_track);
                    out << ", near_base = " << m.near_base << ", near_speed = " << m.near_speed;
                }
                out << "},\n";
            }
            out << "        },\n        gates = {";
            for (size_t i = 0; i < course.gates.size(); ++ i){
                out << (i > 0 ? ", " : "") << "{block = " << course.gates[i].first << ", course = "
                  << course.gates[i].second << "}";
            }
            out << "}\n    },\n";
        }
    }

    Objects Read(
      const ExeImage& exe, const std::vector<int>& story_blocks, const std::vector<int>& gold_saucer_blocks,
      const std::vector<std::string>& textures
    ){
        Objects objects;
        objects.story = ReadCourse(exe, true, story_blocks, textures);
        objects.gold_saucer = ReadCourse(exe, false, gold_saucer_blocks, textures);
        Rules& rules = objects.rules;
        rules.recover_frames = ExeByte(exe, RECOVER_FRAMES);
        rules.reach = static_cast<int32_t>(exe.ReadDword(REACH));
        rules.fast_speed = static_cast<int32_t>(exe.ReadDword(FAST_SPEED));
        rules.crash_speed = static_cast<int32_t>(exe.ReadDword(CRASH_SPEED));
        rules.slow_crash_factor = ReadFloat(exe, exe.ReadDword(SLOW_CRASH_FACTOR));
        rules.story_side_factor = ReadFloat(exe, exe.ReadDword(STORY_OPERANDS.side_factor));
        rules.gold_saucer_side_factor = ReadFloat(exe, exe.ReadDword(GOLD_SAUCER_OPERANDS.side_factor));
        rules.hits_per_point = static_cast<int32_t>(exe.ReadDword(HITS_PER_POINT));
        rules.form_points = static_cast<int32_t>(exe.ReadDword(FORM_POINTS));
        rules.time_points = static_cast<int32_t>(exe.ReadDword(TIME_POINTS));
        rules.balloon_points = ExeByte(exe, BALLOON_POINTS);
        const uint32_t par = exe.ReadDword(PAR_TIMES);
        // The courses are numbered from 1.
        for (int course = 1; course <= COURSES; ++ course)
            rules.par_times.push_back(static_cast<int16_t>(ExeWord(exe, par + course * 2)));
        if (
          rules.hits_per_point <= 0 || rules.form_points <= 0 || rules.time_points <= 0 || rules.balloon_points <= 0
          || rules.reach <= 0 || rules.fast_speed <= 0 || rules.crash_speed <= 0
        ) throw std::runtime_error("ff7.exe doesn't have the rules of the snowboard objects");
        return objects;
    }

    std::string ToLua(const Objects& objects){
        std::ostringstream out;
        out << "-- The objects of the courses of the snowboard minigame, made by ff7.exe. block counts over all the\n"
          "-- tracks (track_starts has the first block of each track); place is where the rider hits it; a point p\n"
          "-- of its models is drawn at p * rotation + position, with p as a row (units of the PlayStation, y down).\n"
          "SnowboardObjects = {\n";
        WriteCourse(out, "story", objects.story);
        WriteCourse(out, "gold_saucer", objects.gold_saucer);
        const Rules& r = objects.rules;
        out << "    rules = {recover_frames = " << r.recover_frames << ", reach = " << r.reach << ", fast_speed = "
          << r.fast_speed << ", crash_speed = " << r.crash_speed << ", slow_crash_factor = ";
        WriteNumber(out, r.slow_crash_factor);
        out << ", story_side_factor = ";
        WriteNumber(out, r.story_side_factor);
        out << ", gold_saucer_side_factor = ";
        WriteNumber(out, r.gold_saucer_side_factor);
        out << ", hits_per_point = " << r.hits_per_point << ", form_points = " << r.form_points << ", time_points = "
          << r.time_points << ", balloon_points = " << r.balloon_points << ", par_times = {";
        for (size_t i = 0; i < r.par_times.size(); ++ i) out << (i > 0 ? ", " : "") << r.par_times[i];
        out << "}}\n}\n";
        return out.str();
    }
}
