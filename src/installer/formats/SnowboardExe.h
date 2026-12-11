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
#include <vector>
#include "installer/effects/ExeImage.h"

/**
 * What the snowboard minigame takes from ff7.exe.
 */
namespace SnowboardExe{

    /**
     * A texture of the models, and where the PlayStation had it in its video memory, which is where the
     * polygons of the models address it.
     */
    struct Texture{
        /** Name of its file in snowboard-us.lgp, without extension. */
        std::string name;
        /** Bits of each pixel: 4, 8 or 16. */
        int bits = 4;
        /** Its place and size in the video memory, in units of 16 bits across and in lines down. */
        int x = 0;
        int y = 0;
        int width = 0;
        int height = 0;
        /**
         * True for the textures that ff7.exe loads in another way (the four colours of the balloon), whose place
         * isn't measured as the one of the others.
         */
        bool special = false;
    };

    /**
     * Points in a block and in the models are in the units of the PlayStation, with y down. Points of blocks have
     * a fourth number, which ff7.exe uses for some of them to keep the measures of the block: the first three are
     * the left edge, the middle and the right edge across it, the next three, its start, middle and end along it,
     * the seventh, how far from a point the triangles under it are looked for, and, from the ninth, the
     * direction of the edges of each row of triangles.
     */
    struct Point{
        int x = 0;
        int y = 0;
        int z = 0;
        int w = 0;
    };

    /**
     * A block of the slope: a grid of 7 by 7 points, from its near edge to its far edge, coloured at each
     * point, and the triangles that join them.
     */
    struct Block{
        static const size_t SIDE = 7;
        static const size_t POINTS = SIDE * SIDE;
        static const size_t TRIANGLES = (SIDE - 1) * (SIDE - 1) * 2;
        /** Kind of the block (3 where the track forks) and three numbers that tell its shape. */
        std::array<int, 4> header{};
        std::array<Point, POINTS> points{};
        /** Red, green and blue of each point. */
        std::array<std::array<uint8_t, 3>, POINTS> colours{};
        /** The points of each triangle. */
        std::array<std::array<uint8_t, 3>, TRIANGLES> triangles{};
        /** Flags of the ground of each triangle: a jump ramp, deep snow... */
        std::array<uint8_t, TRIANGLES> ground{};
    };

    /** A block in its place on a track. */
    struct Placement{
        /** The block. */
        int block = 0;
        /** Where its first point goes. */
        Point position;
        /** Turn of the block around the vertical, in 4096ths of a turn. */
        int yaw = 0;
        /** Models of the scenery in the frame of the block; when it has none, poles stand at its edges. */
        std::array<uint8_t, 4> scenery{};
        /** Flags of the block: the goal (0x80), the ground under the rider (0x20), ramps (0x08, 0x01)... */
        uint8_t flags = 0;
        /** How many blocks after it are drawn, less one. */
        uint8_t ahead = 0;
    };

    /**
     * A track: a run of blocks, which follows the track before it and can fork into two after it.
     */
    struct Track{
        /** The track it follows, or -1. */
        int previous = -1;
        /** The tracks it forks into, at its last block. */
        std::array<int, 2> next{};
        /** In the Gold Saucer, whether the track can't be taken: its fork is a wall. */
        bool closed = false;
        std::vector<Placement> placements;
    };

    /** The slope of one of the versions of the game: the story and the Gold Saucer. */
    struct Course{
        std::vector<Block> blocks;
        std::vector<Track> tracks;
        /** The model of the poles. */
        int pole = 0;
    };

    /** A band of the sky: a rectangle across the screen whose colour goes from its top to its bottom. */
    struct Band{
        /** Its top, from the bottom of the panorama less the gradient offset, and its height, in pixels. */
        int top = 0;
        int height = 0;
        std::array<uint8_t, 3> top_colour{};
        std::array<uint8_t, 3> bottom_colour{};
    };

    /**
     * The sky, which ff7.exe draws on the screen of 320 by 240 pixels before the course: bands of colour, and, in
     * the story, a panorama of mountains around the course, made of textures side by side, which turns with the
     * camera. A pixel of the panorama is (1 << angle_shift) 4096ths of a turn of the camera, around and up.
     */
    struct Sky{
        /** The textures of the panorama, from its left. */
        std::vector<std::string> panorama;
        /** Width of the whole panorama, in pixels. */
        int panorama_width = 0;
        int angle_shift = 0;
        /** Top of the panorama, from the middle of the screen, when the camera is level. */
        int panorama_top = 0;
        /** The pieces it is drawn in. */
        int strip_width = 0;
        int strip_height = 0;
        /** Where the bands start, from the top of the panorama. */
        int band_offset = 0;
        std::vector<Band> story_bands;
        std::vector<Band> gold_saucer_bands;
        /** The colour the screen is cleared to, 0 to 1. */
        std::array<float, 3> clear{};
    };

    /** The tables of a rider. */
    struct Rider{
        /**
         * The script of each state of the rider: 4 bytes per instruction, an operation and its 3 arguments.
         */
        std::vector<std::vector<std::array<uint8_t, 4>>> scripts;
        /** Poses that some states blend: turning, braking... */
        std::vector<int> poses;
    };

    /**
     * How the riders ride: the tables and the numbers of the code of ff7.exe that moves them.
     */
    struct Ride{
        /**
         * For each kind of block, what is in each of its regions (4 across by 4 along): the block, the next or the
         * previous one, a fork, an edge.
         */
        std::vector<uint8_t> regions;
        /** For each state of the riders, what hitting an edge makes of them, 9 entries per state. */
        std::vector<uint8_t> bounces;
        /** For each state, how the camera turns. */
        std::vector<uint8_t> camera_modes;
        /** The buttons that the scripts wait for. */
        std::vector<int> script_buttons;
        /** How the models of a rider are turned in the world, by rows. */
        std::array<float, 9> base{};
        std::vector<Rider> riders;
        /** Numbers of the code, by name, as given by SnowboardExe::CONSTANTS. */
        std::vector<std::pair<std::string, float>> constants;
    };

    struct Tables{
        std::vector<Texture> textures;
        Course story;
        Course gold_saucer;
        /** The points of a block where poles stand. */
        std::vector<int> pole_points;
        Sky sky;
        Ride ride;
    };

    /**
     * Whether the code of the minigame is the one the places of the tables are for.
     */
    bool IsKnownVersion(const ExeImage& exe);

    /**
     * Reads the tables but the ride, without checking the version.
     *
     * @throws std::runtime_error If the executable doesn't have them.
     */
    Tables ReadTables(const ExeImage& exe);

    /**
     * Reads the tables of a known version, with the ride.
     *
     * @throws std::runtime_error If the version is not known.
     */
    Tables Read(const ExeImage& exe);

    /**
     * Writes the courses as a Lua script that sets SnowboardData. Blocks, tracks, points and models are numbered
     * from 0, as ff7.exe numbers them, and the points are in the units of the PlayStation, with y down.
     */
    std::string ToLua(const Tables& tables);
}
