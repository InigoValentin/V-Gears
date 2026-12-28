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
         * True for the textures that ff7.exe loads in another way (the four colours of the balloon), which share
         * their place: the models use the first one, and the drawing moves to the others by the flags of the
         * object.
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
        /** For each state, the sound that the loop of the surface plays while the rider is in it (0 for none). */
        std::vector<int> sounds;
        /** For each state, how the camera turns. */
        std::vector<uint8_t> camera_modes;
        /** The buttons that the scripts wait for. */
        std::vector<int> script_buttons;
        /**
         * For each state, what the goal of the Gold Saucer makes of it: -1 nothing, 0 the state that coasts
         * (goal_coast_state), 1 the state that stops (goal_stop_state).
         */
        std::vector<int> goal_states;
        /** How the models of a rider are turned in the world, by rows. */
        std::array<float, 9> base{};
        std::vector<Rider> riders;
        /** Numbers of the code, by name, as given by SnowboardExe::CONSTANTS. */
        std::vector<std::pair<std::string, float>> constants;
    };

    /** A picture of the font of the minigame: the code that draws it, and its place in the texture. */
    struct Glyph{
        int code = 0;
        int u = 0;
        int v = 0;
        int width = 0;
        int height = 0;
    };

    /**
     * What ff7.exe writes over the race: the time and the speed, in its font (0x725bb4), on a screen of
     * screen_width by screen_height. Texts are lists of codes of the font.
     */
    struct Hud{
        std::string texture;
        int screen_width = 0;
        int screen_height = 0;
        std::vector<Glyph> glyphs;
        /** How far a space moves the next glyph, and how much a glyph overlaps the next one. */
        int space = 0;
        int overlap = 0;
        /** Codes of the marks drawn over the glyph before them, and how far up and left of it. */
        int mark_first = 0;
        int mark_last = 0;
        int mark_x = 0;
        int mark_y = 0;
        /** The label of the time, where it is, and how far right its digits are. */
        std::vector<int> time_label;
        int time_x = 0;
        int time_y = 0;
        int time_digits_x = 0;
        /**
         * The time: a text with the minutes, seconds and thousandths put in, with the first code of the digits;
         * and the text when there is no time.
         */
        std::vector<int> time_text;
        std::vector<int> no_time_text;
        int time_digit = 0;
        /** The best time, in the Gold Saucer, below the time. */
        std::vector<int> best_label;
        int best_y = 0;
        std::vector<int> best_text;
        std::vector<int> no_best_text;
        int best_digit = 0;
        /** The speed: its text, with three digits put in, where it is and the first code of its digits. */
        std::vector<int> speed_text;
        int speed_x = 0;
        int speed_y = 0;
        int speed_digit = 0;
        /** The speed shown is the speed of the rider times speed_scale, shifted right by speed_shift. */
        int speed_scale = 0;
        int speed_shift = 0;
    };

    /**
     * How ff7.exe gives the polygons their place in the textures where it doesn't take it from the video memory
     * (0x728c33). The balloons were four frames side by side on the PlayStation; ff7.exe takes, for the
     * textures loaded in another way, a corner of the whole texture: on the right for the places across that
     * aren't the first of a frame (0, or one before a multiple of frame_width) or are last_u, below for the
     * places down whose bits of below_mask are set. And in the Gold Saucer one texture is drawn mirrored across.
     */
    struct Places{
        int last_u = 0;
        int frame_width = 0;
        int below_mask = 0;
        /** The place in the texture (0 to 1) of the top left, bottom left, top right and bottom right corners. */
        std::array<std::array<float, 2>, 4> corners{};
        /** The texture mirrored in the Gold Saucer, and what its places across are taken from. */
        int mirrored = -1;
        float mirror = 0;
    };

    /** A picture drawn on the screen: where, its place in its texture (0 to 1) and the texture. */
    struct Picture{
        int x = 0;
        int y = 0;
        int width = 0;
        int height = 0;
        float u0 = 0;
        float v0 = 0;
        float u1 = 0;
        float v1 = 0;
        std::string texture;
    };

    /**
     * The result of a race in the Gold Saucer (0x71aecf, 0x719e98, 0x72542c) and the menu after it (0x71a120,
     * 0x723888), on the screen of the Hud, in its font. Texts are lists of codes of the font.
     */
    struct Results{
        /** Frames from the stop of the rider to the result, and from the result to the menu. */
        int goal_wait = 0;
        int menu_wait = 0;
        /**
         * The window grows from its middle: with k = min(frames << window_shift, window_max) >> window_shift,
         * it is at (window_x - window_step_x * k, window_y - window_step_y * k), window_step_width * k wide and
         * window_step_height * k high. Its texture is stretched over it.
         */
        std::string window_texture;
        int window_x = 0;
        int window_y = 0;
        int window_step_x = 0;
        int window_step_y = 0;
        int window_step_width = 0;
        int window_step_height = 0;
        int window_shift = 0;
        int window_max = 0;
        /**
         * The lines: from line_start frames, one more each 1 << line_shift frames. Each has a label at label_x,
         * a number of three digits (number_text with the codes of the digits from digit, without the zeros on
         * the left) at number_x and a suffix at suffix_x, at its line_y.
         */
        int line_start = 0;
        int line_shift = 0;
        int label_x = 0;
        int number_x = 0;
        int suffix_x = 0;
        int digit = 0;
        std::vector<int> line_y;
        std::vector<std::vector<int>> labels;
        std::vector<std::vector<int>> suffixes;
        std::vector<int> number_text;
        /**
         * The colour that blinks (0x7247ac): t = frame & blink_mask, or blink_top - t from blink_half; the
         * grey is (t << blink_shift) + blink_base.
         */
        int blink_mask = 0;
        int blink_half = 0;
        int blink_top = 0;
        int blink_shift = 0;
        int blink_base = 0;
        /** The state the rider changes to, and the picture shown, by the least total each needs (in order). */
        std::vector<std::pair<int, int>> rider_states;
        std::vector<std::pair<int, int>> stamps;
        std::vector<Picture> pictures;
        /** The menu: its items, where the first is and how far apart they are, the cursor and the window. */
        std::vector<std::vector<int>> menu_items;
        int menu_x = 0;
        int menu_y = 0;
        int menu_spacing = 0;
        std::vector<int> cursor;
        int cursor_x = 0;
        std::array<int, 4> menu_window{};
        /** The menu of the pause (0x71af7f, the first of the table without the option): same parts. */
        std::vector<std::vector<int>> pause_items;
        int pause_x = 0;
        int pause_y = 0;
        std::array<int, 4> pause_window{};
        /**
         * All the menus of the pause (0x71b044): the pages 0 (continue, retry, exit), 1 (the same with the option,
         * in the time attack), 2 (ghost, surface) and 3 and 4 (their choices).
         */
        struct Page{
            int x = 0;
            int y = 0;
            std::array<int, 4> window{};
            std::vector<std::vector<int>> items;
        };
        std::vector<Page> pause_pages;
        /**
         * The ranking of the time attack (0x725840): its window grows as the one of the result (k = min(frames <<
         * rank_shift, rank_max) >> rank_shift: it is at (rank_x - (k << rank_x_shift), rank_y - k * rank_y_step), its
         * size (k << rank_width_shift) by (k * rank_height_step)); from rank_start frames a row comes each 1 <<
         * rank_row_shift frames, as many as rank_rows. The header is a text whose code at rank_letter (from 0) is
         * rank_letter_base plus the course (from 0); the rows have a label and a time (0 shows dashes), at the
         * places given.
         */
        int rank_shift = 0;
        int rank_max = 0;
        int rank_x = 0;
        int rank_x_shift = 0;
        int rank_y = 0;
        int rank_y_step = 0;
        int rank_width_shift = 0;
        int rank_height_step = 0;
        int rank_start = 0;
        int rank_row_shift = 0;
        int rank_rows = 0;
        std::vector<int> rank_header;
        int rank_header_x = 0;
        int rank_header_y = 0;
        int rank_letter = 0;
        int rank_letter_base = 0;
        int rank_label_x = 0;
        int rank_time_x = 0;
        std::vector<int> rank_row_y;
        std::vector<std::vector<int>> rank_labels;
        /**
         * After the ranking comes the menu once ta_menu_wait frames have gone (0x719f9e), and the rider shows how it
         * went by the points of the balloons: ta_state_top from ta_points_top, ta_state_mid from ta_points_mid, and
         * ta_state_low under that.
         */
        int ta_menu_wait = 0;
        int ta_points_top = 0;
        int ta_points_mid = 0;
        int ta_state_top = 0;
        int ta_state_mid = 0;
        int ta_state_low = 0;
    };

    struct Tables{
        std::vector<Texture> textures;
        Places places;
        Course story;
        Course gold_saucer;
        /** The points of a block where poles stand. */
        std::vector<int> pole_points;
        Sky sky;
        Ride ride;
        Hud hud;
        Results results;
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
