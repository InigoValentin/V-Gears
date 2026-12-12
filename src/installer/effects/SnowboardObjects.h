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

#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>
#include "installer/effects/ExeImage.h"

/**
 * The objects of the courses of the snowboard minigame (balloons, trees, flags, snowmen...), as ff7.exe makes them
 * when the rider gets near their block: their code is run to learn where each one is, how it is drawn, and what
 * happens to the rider who runs into it.
 */
namespace SnowboardObjects{

    /** An object, as ff7.exe makes it. */
    struct Object{

        /** The block it belongs to, counted over all the tracks. */
        int block = 0;

        /** True if it stays after the rider leaves its block (in the Gold Saucer). */
        bool persistent = false;

        /** Its models (the second one is 0 if it has only one). */
        std::array<int, 2> models{};

        /**
         * Where it is drawn: a point p of its models is at p * rotation + position, with p as a row, in the
         * units of the PlayStation, with y down. Empty for the objects that aren't drawn when they are made.
         */
        std::array<float, 9> rotation{};
        std::array<float, 3> position{};
        bool drawn = false;

        /**
         * Where it is made, as ff7.exe keeps it (4096ths of a unit, y down), the angles of its turn (4096ths of a
         * turn) and the lowest it can fall (as the same kind of position), which what moves it needs.
         */
        std::array<int, 3> origin{};
        std::array<int, 3> angles{};
        int limit = 0;

        /** Its motion in the motions of the course, -1 if it has none. */
        int motion = -1;

        /** Its place for the hits, in units: x, y and z. */
        std::array<int, 3> place{};

        /** How far from it the rider hits it, across, and how far above its place (and above that) it reaches. */
        int radius = 0;
        int above = 0;
        int below = 0;

        /**
         * What happens to the rider who hits it: the new state of the rider, by speed (slow, fast) and by height
         * (low, high): 0 stops the rider, 0xff lets the object take the hit alone, 0x80 a crash by speed, 0x81 a
         * slow crash.
         */
        std::array<int, 4> reactions{};

        /** The code that moves it, which tells its kind, and the numbers it is made with. */
        uint32_t kind = 0;
        std::array<uint32_t, 4> parameters{};

        /** True if it is hidden when it is made. */
        bool hidden = false;

        /** The count of the frames of its animation when it is made. */
        int counter = 0;

        /** The colour it is drawn with, from the tints of the balloons (the low bits of its draw flags). */
        int tint = 0;

        /** Points that the rider wins by taking it, if any. */
        int points = 0;

        /** The sound it makes when the rider takes it (balloons), 0 for none. */
        int sound = 0;

        /** For the balloons that start the time attack or speed the rider up: "time_attack", "boost" or empty. */
        std::string special;

        /** True if ff7.exe makes it in the time attack too. */
        bool time_attack = false;
    };

    /**
     * How the balloons of a course move (0x72ded8 in the Gold Saucer, 0x7326c3 in the story): each frame, the
     * count of their animation goes on; its frame is (count >> frame_shift) & frame_mask, which is added to their
     * first model, and, in the Gold Saucer, to their texture (from the first of textures); and they go up and
     * down, by twice the sine of count << bob_shift (in 4096ths of a turn, and of a unit) each frame. Their
     * vertices have the colour of their tint (0x728d79), which colours the texture.
     */
    struct Balloons{

        /** The kind of the balloons. */
        uint32_t kind = 0;

        int first_model = 0;
        int frame_shift = 0;
        int frame_mask = 0;
        int bob_shift = 0;

        /** The textures of the frames, or none. */
        std::vector<std::string> textures;

        /** The colours of the tints, as alpha, red, green and blue bytes from the highest. */
        std::vector<uint32_t> tints;
    };

    /**
     * What an object does frame by frame, as ff7.exe runs its code (recorded by running it): its angles and
     * position as the change from where it was made (4096ths of a turn and of a unit), the radius with which it
     * is hit, whether it belongs to the block of the rider (it goes where the rider goes), and whether it is drawn
     * (it blinks while it goes away). The recording ends when the object goes away.
     */
    struct Piece;

    struct Track{
        std::vector<int> angles;
        std::vector<int> position;
        std::vector<int> radius;
        std::vector<int> follows;
        std::vector<int> visible;
        /** How much the position changes for each unit of the velocity of the rider across and along (3 each frame). */
        std::vector<float> by_x;
        std::vector<float> by_z;
        /** The two models it has each frame, when they change (empty if not). */
        std::vector<int> models;
        /** The sounds it makes: the frame and the number of each. */
        std::vector<int> sounds;
        /** What it makes while it does this (the pieces it breaks into). */
        std::vector<Piece> pieces;

        size_t Frames() const{return radius.size();}
    };

    /**
     * An object that another makes, as a track does: it is made in the frame spawn of the track, with the models
     * and the angles that it has then, at offset (4096ths of a unit) from where the first one started; its own
     * track is the change from there, and it goes away when the track ends.
     */
    struct Piece{
        int spawn = 0;
        std::array<int, 2> models{};
        std::array<int, 3> angles{};
        std::array<int, 3> offset{};
        Track track;
    };

    /**
     * How a kind of object moves: by itself (idle, repeats every period frames) and when the rider hits it, softly
     * or hard (the rider is fast): then the track is for a rider with no velocity (by_x and by_z add what the
     * velocity of the rider does), and hard_back is the one that ff7.exe takes when the track of the rider goes
     * the other way, if it differs.
     */
    struct Motion{
        uint32_t kind = 0;
        int model = 0;
        int parameter = 0;
        int period = 0;
        Track idle;
        Track soft;
        Track hard;
        Track hard_back;
        /** What it does when the rider comes closer than near_base + near_speed * speed (units), if it does. */
        Track near_track;
        float near_base = 0;
        float near_speed = 0;
    };

        /** The objects of a course. */
    struct Course{

        /** The first block of each track, counted over all the tracks. */
        std::vector<int> track_starts;

        std::vector<Object> objects;

        Balloons balloons;

        /** How the kinds of objects that move do it; the objects name theirs. */
        std::vector<Motion> motions;

        /**
         * The gates: when the rider reaches one of these blocks (counted over all the tracks) and the time isn't
         * running, the time of a course starts. A map from the block to the course, from 1.
         */
        std::vector<std::pair<int, int>> gates;
    };

    /** What happens when the rider runs into an object, and how the result of a race is counted. */
    struct Rules{

        /** The frames that the rider can't hit anything after a crash. */
        int recover_frames = 0;

        /** How far below its place an object reaches. */
        int reach = 0;

        /** The speed over which a hit is fast, and over which a crash by speed is fast. */
        int fast_speed = 0;
        int crash_speed = 0;

        /** What the speed is multiplied by in a slow crash, and what part of it a side hit takes away. */
        float slow_crash_factor = 0;
        float story_side_factor = 0;
        float gold_saucer_side_factor = 0;

        /** The result of a race in the Gold Saucer: the points for the form, the time and the balloons. */
        int hits_per_point = 0;
        int form_points = 0;
        int time_points = 0;
        int balloon_points = 0;

        /** The time in seconds that each course takes for half the time points. */
        std::vector<int> par_times;
    };

    struct Objects{
        Course story;
        Course gold_saucer;
        Rules rules;
    };

    /**
     * Reads the objects.
     *
     * @param[in] exe ff7.exe, of the version that SnowboardExe knows.
     * @param[in] story_blocks Blocks of each track of the story.
     * @param[in] gold_saucer_blocks Blocks of each track of the Gold Saucer.
     * @param[in] textures The textures of the frames of the balloons, in their order.
     * @return The objects of both courses.
     * @throw std::runtime_error If the code doesn't run as expected.
     */
    Objects Read(
      const ExeImage& exe, const std::vector<int>& story_blocks, const std::vector<int>& gold_saucer_blocks,
      const std::vector<std::string>& textures
    );

    /**
     * Writes the objects as a Lua script that defines SnowboardObjects.
     *
     * @param[in] objects The objects.
     * @return The script.
     */
    std::string ToLua(const Objects& objects);
}
