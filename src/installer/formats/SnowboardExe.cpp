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

#include <cctype>
#include <cmath>
#include <cstring>
#include <limits>
#include <sstream>
#include <stdexcept>
#include "installer/formats/SnowboardExe.h"

namespace SnowboardExe{

    namespace{

        /** The code of the minigame, and the FNV-1a hash it has in the version the addresses are for. */
        const uint32_t CODE_START = 0x718d70;
        const uint32_t CODE_END = 0x72c000;
        const uint32_t CODE_HASH = 0x96afd9ee;

        /**
         * The textures of the models, which 0x728012 goes through: operands of its instructions with the address
         * of the list, the size of each entry and how many there are.
         */
        const uint32_t TEXTURE_LIST = 0x72805e;
        const uint32_t TEXTURE_SIZE = 0x728044;
        const uint32_t TEXTURE_COUNT = 0x728038;
        /** The first and the last texture that are loaded in another way. */
        const uint32_t SPECIAL_FIRST = 0x72815d;
        const uint32_t SPECIAL_LAST = 0x728163;
        /** Offsets in an entry: the depth of its pixels (0 for 4 bits), its rectangle and its name. */
        const uint32_t TEXTURE_DEPTH = 0x04;
        const uint32_t TEXTURE_RECTANGLE = 0x10;
        const uint32_t TEXTURE_NAME = 0x2c;
        const size_t MAX_TEXTURES = 64;
        const size_t MAX_NAME = 16;

        /**
         * The tables of a course, which 0x719120 gives the minigame: operands of its instructions with the
         * address of the blocks, of the table after them, of the tracks and of the table after them.
         */
        struct CourseOperands{
            uint32_t blocks;
            uint32_t blocks_end;
            uint32_t tracks;
            uint32_t tracks_end;
            /** Operand with the model of the poles, in 0x71d49d. */
            uint32_t pole;
        };
        const CourseOperands STORY = {0x71920c, 0x71921c, 0x71927a, 0x719289, 0x71d714};
        const CourseOperands GOLD_SAUCER = {0x71915b, 0x71916a, 0x7191c8, 0x7191d8, 0x71d770};
        /** Operand with the size of a block, in 0x71ce07. */
        const uint32_t BLOCK_SIZE = 0x71cef8;
        /** Offsets in a block: its header, its points, their colours and the triangles. */
        const uint32_t BLOCK_POINTS = 0x8;
        const uint32_t BLOCK_COLOURS = 0x190;
        const uint32_t BLOCK_TRIANGLES = 0x254;
        const uint32_t BLOCK_END = BLOCK_TRIANGLES + SnowboardExe::Block::TRIANGLES * 4;
        /**
         * A track: the number of blocks (16 bits), the track before it (byte 3, 0xFF for none), the two after it
         * (bytes 4 and 5) and the addresses of its lists: the blocks, two lists of a byte per block, the
         * scenery, the turns and the positions.
         */
        const uint32_t TRACK_SIZE = 32;
        const uint32_t TRACK_CLOSED = 2;
        const uint32_t TRACK_PREVIOUS = 3;
        const uint32_t TRACK_NEXT = 4;
        const uint32_t TRACK_BLOCKS = 0x8;
        const uint32_t TRACK_FLAGS = 0xc;
        const uint32_t TRACK_AHEAD = 0x10;
        const uint32_t TRACK_SCENERY = 0x14;
        const uint32_t TRACK_YAWS = 0x18;
        const uint32_t TRACK_POSITIONS = 0x1c;
        /** Operands with the number of poles of a block and the address of the list of their points. */
        const uint32_t POLE_COUNT = 0x71d635;
        const uint32_t POLE_POINTS = 0x71d649;
        /**
         * The sky, which 0x723cb0 draws: operands with the shift from angles to pixels, the top of the panorama
         * (subtracted), its width, the size of its pieces (width in the low half), the offset of the bands and, for
         * the Gold Saucer and the story, the number of bands and the address of their list. The list has 12
         * bytes per band: its top and its height (16 bits each), and the colours of its top and its bottom.
         */
        const uint32_t SKY_SHIFT = 0x723d2d;
        const uint32_t SKY_TOP = 0x723d32;
        const uint32_t SKY_WIDTH = 0x723d4b;
        const uint32_t SKY_STRIP = 0x723dc9;
        const uint32_t SKY_BAND_OFFSET = 0x723e25;
        const uint32_t SKY_GOLD_SAUCER_COUNT = 0x723e35;
        const uint32_t SKY_GOLD_SAUCER_BANDS = 0x723e3c;
        const uint32_t SKY_STORY_COUNT = 0x723e45;
        const uint32_t SKY_STORY_BANDS = 0x723e4c;
        const uint32_t BAND_SIZE = 12;
        const size_t MAX_BANDS = 8;
        /** Operands with the names of the textures of the panorama, which 0x722d1a loads in the story. */
        const uint32_t PANORAMA[] = {0x722dfd, 0x722e1e, 0x722e3f, 0x722e60, 0x722e81, 0x722ea2, 0x722ec3, 0x722ee4};
        /** Operands with the red, green and blue the screen is cleared to, as floats, in 0x718e8f. */
        const uint32_t CLEAR[] = {0x718ea2, 0x718ea7, 0x718eac};
        const size_t MAX_BLOCKS = 256;
        const size_t MAX_TRACKS = 32;
        const size_t MAX_PLACEMENTS = 4096;
        const size_t MAX_POLES = 16;

        /**
         * How a number of the code is in its operand: a byte, a byte with sign, 16 or 32 bits, a float, or the
         * address of a float.
         */
        enum OperandKind{BYTE, SIGNED_BYTE, WORD, DWORD, FLOAT, FLOAT_AT};

        /** A number of the code that rides the snowboard: its name and the operand with it. */
        struct Constant{
            const char* name;
            uint32_t operand;
            OperandKind kind;
        };

        /**
         * The numbers of the code that moves the rider (0x7206ab and the states it runs, from 0x720330 to
         * 0x722c45), follows the course (0x71d7fb to 0x71f6d6) and places the camera (0x71f6d7). Speeds and
         * positions are in 4096ths of the units of the PlayStation per frame, angles in 4096ths of a turn (or in
         * radians for the floats), unless the name says otherwise.
         */
        const Constant CONSTANTS[] = {
            {"stand_speed", 0x720ebf, DWORD},
            {"jump_air", 0x720eed, BYTE},
            {"turn_speed", 0x720f26, BYTE},
            {"slow_turn", 0x720f3f, FLOAT_AT},
            {"brake_buttons", 0x720fa5, DWORD},
            {"brake_speed", 0x720fb6, DWORD},
            {"push_speed", 0x720fd0, DWORD},
            {"follow_speed", 0x7223a3, DWORD},
            {"follow_rate", 0x7223cd, FLOAT},
            {"sharp_turn_buttons", 0x721067, BYTE},
            {"sharp_turn_extra", 0x72106e, BYTE},
            {"turn_target", 0x721071, BYTE},
            {"turn_lean", 0x721123, BYTE},
            {"turn_lean_shift", 0x721130, BYTE},
            {"turn_blend_shift", 0x72115b, BYTE},
            {"turn_count_shift", 0x72119a, BYTE},
            {"steer_air", 0x721652, BYTE},
            {"steer_speed_shift", 0x72166d, BYTE},
            {"steer_scale", 0x721672, DWORD},
            {"steer_fade_air", 0x721693, BYTE},
            {"steer_fade", 0x72169e, DWORD},
            {"steer_fade_shift", 0x7216ac, BYTE},
            {"steer_angle_shift", 0x7216b5, BYTE},
            {"steer_drag_shift", 0x7216ec, BYTE},
            {"steer_drag", 0x7216ee, DWORD},
            {"steer_drag_out_shift", 0x7216f6, BYTE},
            {"crash_shift", 0x721824, BYTE},
            {"crash_turn", 0x721826, DWORD},
            {"big_jump_speed", 0x7215b3, DWORD},
            {"big_jump_cell", 0x7215c9, BYTE},
            {"big_jump_block", 0x7215f7, BYTE},
            {"brake_shift", 0x721d59, DWORD},
            {"brake_turn", 0x721d8a, DWORD},
            {"brake_step", 0x721daa, BYTE},
            {"brake_blend_shift", 0x721dde, BYTE},
            {"brake_blend_offset", 0x721de1, DWORD},
            {"brake_friction", 0x721e2f, FLOAT},
            {"push_shift", 0x721aee, DWORD},
            {"push_force", 0x721b0f, FLOAT},
            {"push_turn_shift", 0x721b5c, BYTE},
            {"push_turn", 0x721b5e, DWORD},
            {"push_stop_speed", 0x721c04, DWORD},
            {"side_keep_gold_saucer", 0x72189a, FLOAT},
            {"side_keep_story", 0x7218a3, FLOAT},
            {"side_wobble_range", 0x7218b8, BYTE},
            {"side_wobble", 0x7218bb, SIGNED_BYTE},
            {"side_random_mask", 0x72192b, BYTE},
            {"side_random_add", 0x72192e, BYTE},
            {"side_wobble_mask", 0x7219be, SIGNED_BYTE},
            {"side_wobble_step", 0x7219c1, BYTE},
            {"crash_keep", 0x722063, FLOAT},
            {"crash_fast", 0x7220ec, DWORD},
            {"crash_variants", 0x722100, DWORD},
            {"crash_hits", 0x7220d8, BYTE},
            {"slide_friction", 0x72219a, FLOAT},
            {"slide_air", 0x7221a7, BYTE},
            {"slide_slow", 0x7221e1, DWORD},
            {"slide_shift", 0x7221f0, DWORD},
            {"slide_stop", 0x722209, DWORD},
            {"slide_wait", 0x722217, DWORD},
            {"fall_spin", 0x721f1d, WORD},
            {"fall_time", 0x721eb0, WORD},
            {"fall_slow", 0x721f99, DWORD},
            {"fall_spin_shift", 0x721fce, BYTE},
            {"recover_rate", 0x721ca7, FLOAT},
            {"slope_speed", 0x722466, FLOAT_AT},
            {"gold_saucer_slope_boost", 0x72258b, FLOAT_AT},
            {"ramp_cell", 0x7225f3, BYTE},
            {"ramp_shift", 0x722601, BYTE},
            {"air_drag_shift", 0x72262f, BYTE},
            {"air_drag_base", 0x722631, DWORD},
            {"air_drag_min", 0x72263d, BYTE},
            {"speed_scale", 0x722707, FLOAT},
            {"gravity", 0x722826, FLOAT},
            {"snap_block", 0x722798, BYTE},
            {"bounce_stop_speed", 0x71e4f9, DWORD},
            {"bounce_slow", 0x7229f4, FLOAT_AT},
            {"bounce_speed_1", 0x722958, DWORD},
            {"bounce_speed_2", 0x72296f, DWORD},
            {"bounce_angle_1", 0x722981, DWORD},
            {"bounce_angle_2", 0x722993, DWORD},
            {"bounce_stride", 0x72294c, BYTE},
            {"bounce_side_cells", 0x722a2d, DWORD},
            {"bounce_side_cell", 0x722a35, BYTE},
            {"sound_bounce", 0x722a47, DWORD},
            {"sound_bounce_slow", 0x7229de, DWORD},
            {"sound_bounce_channel", 0x722a4c, BYTE},
            {"sound_loop_command", 0x722b34, BYTE},
            {"sound_loop_air", 0x722a73, BYTE},
            {"sound_loop_shift", 0x722bb5, BYTE},
            {"sound_loop_cap", 0x722bca, BYTE},
            {"music_story", 0x719692, DWORD},
            {"music_gold_saucer", 0x72015c, BYTE},
            {"music_story_volume", 0x7196eb, DWORD},
            {"tilt_z_shift", 0x71ba7a, BYTE},
            {"tilt_x_shift", 0x71baee, BYTE},
            {"tilt_air", 0x71f1c4, BYTE},
            {"camera_follow_speed", 0x71f765, DWORD},
            {"camera_clamp", 0x71f83c, DWORD},
            {"camera_rate_shift", 0x71f898, BYTE},
            {"camera_rate_min", 0x71f89f, BYTE},
            {"camera_jump_pitch", 0x71f918, DWORD},
            {"camera_air", 0x71f92c, BYTE},
            {"camera_air_pitch", 0x71f932, DWORD},
            {"camera_slope_pitch", 0x71f972, BYTE},
            {"camera_pitch_offset", 0x71f97b, BYTE},
            {"camera_pitch_step", 0x71f99a, BYTE},
            {"camera_height", 0x71f9d8, FLOAT},
            {"camera_distance", 0x71f9df, FLOAT},
            // The projection of the screen (call 0x67c37e at 0x71910f): the field of view in degrees.
            {"camera_fov", 0x71910b, FLOAT},
            // The end of the story (0x71a855, 0x71a924, 0x71aa0b): the rider jumps in the last rows of the last block, goes
            // off the course lifted by a force, and after some frames the picture fades to white, by steps, and then to
            // black.
            {"end_jump_cell", 0x71a8c2, BYTE},
            {"end_jump_state", 0x71a8f5, WORD},
            {"end_lift", 0x71a934, FLOAT_AT},
            {"end_wait", 0x71a9d2, BYTE},
            {"end_fade_in", 0x71a9dd, BYTE},
            {"end_fade_limit", 0x71a9f9, DWORD},
            {"end_fade_out", 0x71aa16, BYTE},
            {"camera_start_yaw", 0x71c32b, FLOAT},
            {"camera_rider_lift", 0x71f668, BYTE},
            {"start_state", 0x71974a, BYTE},
            {"jump_speed", 0x720518, FLOAT_AT},
            // After the goal in the Gold Saucer (0x71adcf, 0x722280).
            {"goal_coast_state", 0x71ae10, WORD},
            {"goal_stop_state", 0x71ae20, WORD},
            {"turnaround_slow", 0x7222b6, FLOAT},
            {"turnaround_step", 0x7222fa, BYTE},
            {"turnaround_max", 0x7222ed, BYTE},
            {"turnaround_window", 0x722360, BYTE},
            {"turnaround_back", 0x722355, DWORD},
            // The camera flies in as the race begins (0x719c95): the frames it takes, the frames of the fade,
            // and how the angles, the height and the distance of the camera grow with the frame.
            {"intro_length", 0x719d24, DWORD},
            {"intro_fade", 0x719cf1, DWORD},
            {"intro_shift", 0x719d32, BYTE},
            {"intro_pitch_mul", 0x719d2f, BYTE},
            {"intro_pitch_sub", 0x719d35, BYTE},
            {"intro_yaw_shift", 0x719d42, BYTE},
            {"intro_yaw_base", 0x719d47, DWORD},
            {"intro_height_shift", 0x719d6a, BYTE},
            {"intro_height_base", 0x719d70, BYTE},
            {"intro_distance_mul", 0x719d7d, DWORD},
            {"intro_distance_base", 0x719d86, BYTE}
        };

        /**
         * Operands of 0x71adcf, which changes the state of the rider after the goal: by a table of the cases of
         * the states from 1 (and its last state), and the cases that coast and stop.
         */
        const uint32_t GOAL_CASES = 0x71adf8;
        const uint32_t GOAL_LAST_CASE = 0x71adee;
        const uint32_t GOAL_JUMPS = 0x71adff;
        const uint32_t GOAL_COAST = 0x71ae03;
        const uint32_t GOAL_STOP = 0x71ae14;

        /**
         * Operands of the tables of the ride: what is in each region of a block (0x71d855), the effect of hitting
         * an edge (0x722935), how the camera turns in each state (0x71f6d7), the buttons the scripts wait for
         * (0x72055e), the tables of each rider and their size (0x7206ab), the functions of the states, whose
         * number is the number of states (0x7206ab), the turn of the models (0x7206ab), the shift from a state to
         * its script (0x720d5d) and the number of operations of the scripts (0x720d5d).
         */
        const uint32_t REGIONS = 0x71d98a;
        const uint32_t BOUNCES = 0x7229a9;
        /** The operand of the "mov cx, [state * 2 + table]" of the loop of the surface (0x722a86): the sound of each state. */
        const uint32_t SURFACE_SOUNDS = 0x722a8a;
        const uint32_t BOUNCE_STRIDE = 0x72294c;
        const uint32_t CAMERA_MODES = 0x71f735;
        const uint32_t SCRIPT_BUTTONS = 0x7205a4;
        const uint32_t RIDER_TABLES = 0x7206c1;
        const uint32_t RIDER_TABLE_SIZE = 0x7206be;
        const uint32_t STATE_FUNCTIONS = 0x720744;
        const uint32_t BASE = 0x720910;
        const uint32_t SCRIPT_SHIFT = 0x720dc3;
        /** Operand with the list of the poses of each rider, which ends with 0, in 0x72656d. */
        const uint32_t RIDER_POSES = 0x7265e0;
        /**
         * Operands of what is written over the race: the name of the texture of the font (0x722d1a), the size of
         * the screen (0x723226), the list of the glyphs, the move of a space, the overlap of the glyphs and the
         * marks drawn over the glyph before them (0x725bb4), the time and the best time (0x723280, 0x7233c7,
         * 0x7234f3) and the speed (0x723280, 0x72373d).
         */
        const uint32_t HUD_TEXTURE = 0x722d4b;
        const uint32_t HUD_SCREEN_WIDTH = 0x723258;
        const uint32_t HUD_SCREEN_HEIGHT = 0x72326c;
        const uint32_t HUD_GLYPHS = 0x725c51;
        const uint32_t HUD_SPACE = 0x725c00;
        const uint32_t HUD_OVERLAP = 0x725c8e;
        const uint32_t HUD_MARK_FIRST = 0x725c10;
        const uint32_t HUD_MARK_LAST = 0x725c1e;
        const uint32_t HUD_MARK_X = 0x725c35;
        const uint32_t HUD_MARK_Y = 0x725c3e;
        const uint32_t HUD_TIME_LABEL = 0x723410;
        const uint32_t HUD_TIME_X = 0x723361;
        const uint32_t HUD_TIME_Y = 0x72335f;
        const uint32_t HUD_TIME_DIGITS_X = 0x72345d;
        const uint32_t HUD_TIME_TEXT = 0x72343b;
        const uint32_t HUD_NO_TIME_TEXT = 0x723487;
        const uint32_t HUD_TIME_DIGIT = 0x723434;
        const uint32_t HUD_BEST_LABEL = 0x723519;
        const uint32_t HUD_BEST_Y = 0x7234b0;
        const uint32_t HUD_BEST_TEXT = 0x72354c;
        const uint32_t HUD_NO_BEST_TEXT = 0x723598;
        const uint32_t HUD_BEST_DIGIT = 0x723545;
        const uint32_t HUD_SPEED_TEXT = 0x723747;
        const uint32_t HUD_SPEED_X = 0x723376;
        const uint32_t HUD_SPEED_Y = 0x723374;
        const uint32_t HUD_SPEED_DIGITS_X = 0x7237fa;
        const uint32_t HUD_SPEED_DIGIT = 0x7237c2;
        const uint32_t HUD_SPEED_SCALE = 0x723344;
        const uint32_t HUD_SPEED_SHIFT = 0x723353;
        /** The glyphs start at this code (0x725bb4 takes 8 bytes per code from it), and end at the last capital. */
        const int FIRST_GLYPH = 0x10;
        const int LAST_GLYPH = 0x5f;
        const uint32_t MAX_TEXT = 32;
        /** Kinds of blocks, regions per kind, buttons the scripts can wait for, poses in the table of a rider. */
        const uint32_t BLOCK_KINDS = 4;
        const uint32_t REGIONS_PER_KIND = 16;
        const uint32_t SCRIPT_BUTTON_COUNT = 8;
        const uint32_t RIDER_TABLE_POSES = 5;
        const uint32_t MAX_STATES = 64;
        const uint32_t MAX_RIDERS = 8;
        const uint32_t MAX_SCRIPT = 256;

        const ExeImage::Section* Find(const ExeImage& exe, const uint32_t address, const uint32_t size){
            for (const ExeImage::Section& section : exe.GetSections()){
                if (address < section.address) continue;
                if (address - section.address + static_cast<size_t>(size) <= section.data.size()) return &section;
            }
            return nullptr;
        }

        uint8_t ReadByte(const ExeImage& exe, const uint32_t address){
            const ExeImage::Section* section = Find(exe, address, 1);
            if (section == nullptr) throw std::runtime_error("ff7.exe doesn't have the tables of the snowboard minigame");
            return section->data[address - section->address];
        }

        uint32_t ReadDword(const ExeImage& exe, const uint32_t address){
            uint32_t value = 0;
            for (uint32_t i = 0; i < 4; ++ i) value |= static_cast<uint32_t>(ReadByte(exe, address + i)) << (8 * i);
            return value;
        }

        int16_t ReadShort(const ExeImage& exe, const uint32_t address){
            return static_cast<int16_t>(ReadByte(exe, address) | (ReadByte(exe, address + 1) << 8));
        }

        [[noreturn]] void Fail(){throw std::runtime_error("ff7.exe doesn't have the course of the snowboard minigame");}

        SnowboardExe::Block ReadBlock(const ExeImage& exe, const uint32_t address){
            SnowboardExe::Block block;
            for (size_t i = 0; i < block.header.size(); ++ i) block.header[i] = ReadShort(exe, address + 2 * i);
            for (size_t i = 0; i < SnowboardExe::Block::POINTS; ++ i){
                const uint32_t point = address + BLOCK_POINTS + 8 * i;
                block.points[i] = {
                  ReadShort(exe, point), ReadShort(exe, point + 2), ReadShort(exe, point + 4), ReadShort(exe, point + 6)
                };
                for (uint32_t c = 0; c < 3; ++ c) block.colours[i][c] = ReadByte(exe, address + BLOCK_COLOURS + 4 * i + c);
            }
            for (size_t i = 0; i < SnowboardExe::Block::TRIANGLES; ++ i){
                for (uint32_t v = 0; v < 3; ++ v){
                    const uint8_t point = ReadByte(exe, address + BLOCK_TRIANGLES + 4 * i + v);
                    if (point >= SnowboardExe::Block::POINTS) Fail();
                    block.triangles[i][v] = point;
                }
                block.ground[i] = ReadByte(exe, address + BLOCK_TRIANGLES + 4 * i + 3);
            }
            return block;
        }

        SnowboardExe::Course ReadCourse(const ExeImage& exe, const CourseOperands& operands){
            SnowboardExe::Course course;
            const uint32_t block_size = ReadDword(exe, BLOCK_SIZE);
            if (block_size < BLOCK_END) Fail();
            const uint32_t blocks = ReadDword(exe, operands.blocks);
            const uint32_t blocks_end = ReadDword(exe, operands.blocks_end);
            if (blocks_end <= blocks || (blocks_end - blocks) % block_size != 0) Fail();
            const uint32_t block_count = (blocks_end - blocks) / block_size;
            if (block_count > MAX_BLOCKS) Fail();
            for (uint32_t i = 0; i < block_count; ++ i) course.blocks.push_back(ReadBlock(exe, blocks + i * block_size));
            const uint32_t tracks = ReadDword(exe, operands.tracks);
            const uint32_t tracks_end = ReadDword(exe, operands.tracks_end);
            if (tracks_end <= tracks || (tracks_end - tracks) % TRACK_SIZE != 0) Fail();
            const uint32_t track_count = (tracks_end - tracks) / TRACK_SIZE;
            if (track_count > MAX_TRACKS) Fail();
            for (uint32_t t = 0; t < track_count; ++ t){
                const uint32_t record = tracks + t * TRACK_SIZE;
                SnowboardExe::Track track;
                track.closed = ReadByte(exe, record + TRACK_CLOSED) != 0;
                const uint8_t previous = ReadByte(exe, record + TRACK_PREVIOUS);
                track.previous = previous == 0xFF ? -1 : previous;
                for (uint32_t n = 0; n < 2; ++ n) track.next[n] = ReadByte(exe, record + TRACK_NEXT + n);
                const int count = ReadShort(exe, record);
                if (count <= 0 || static_cast<size_t>(count) > MAX_PLACEMENTS) Fail();
                if (track.previous >= static_cast<int>(track_count)) Fail();
                for (const int next : track.next) if (next >= static_cast<int>(track_count)) Fail();
                const uint32_t ids = ReadDword(exe, record + TRACK_BLOCKS);
                const uint32_t flags = ReadDword(exe, record + TRACK_FLAGS);
                const uint32_t ahead = ReadDword(exe, record + TRACK_AHEAD);
                const uint32_t scenery = ReadDword(exe, record + TRACK_SCENERY);
                const uint32_t yaws = ReadDword(exe, record + TRACK_YAWS);
                const uint32_t positions = ReadDword(exe, record + TRACK_POSITIONS);
                for (uint32_t i = 0; i < static_cast<uint32_t>(count); ++ i){
                    SnowboardExe::Placement placement;
                    placement.block = ReadByte(exe, ids + i);
                    if (placement.block >= static_cast<int>(block_count)) Fail();
                    placement.flags = ReadByte(exe, flags + i);
                    placement.ahead = ReadByte(exe, ahead + i);
                    for (uint32_t s = 0; s < 4; ++ s) placement.scenery[s] = ReadByte(exe, scenery + 4 * i + s);
                    placement.yaw = ReadShort(exe, yaws + 2 * i);
                    placement.position = {
                      static_cast<int32_t>(ReadDword(exe, positions + 12 * i)),
                      static_cast<int32_t>(ReadDword(exe, positions + 12 * i + 4)),
                      static_cast<int32_t>(ReadDword(exe, positions + 12 * i + 8))
                    };
                    track.placements.push_back(placement);
                }
                course.tracks.push_back(track);
            }
            course.pole = ReadShort(exe, operands.pole);
            return course;
        }

        template<typename List, typename Get> void WriteList(
          std::ostringstream& out, const char* name, const List& list, const Get& get
        ){
            out << name << " = {";
            bool first = true;
            for (const auto& item : list){
                for (const int value : get(item)){
                    out << (first ? "" : ", ") << value;
                    first = false;
                }
            }
            out << "}";
        }

        void WriteBands(std::ostringstream& out, const char* name, const std::vector<SnowboardExe::Band>& bands){
            out << "        " << name << " = {\n";
            for (const SnowboardExe::Band& band : bands){
                const auto& t = band.top_colour;
                const auto& b = band.bottom_colour;
                out << "            {top = " << band.top << ", height = " << band.height << ", top_colour = {"
                  << int(t[0]) << ", " << int(t[1]) << ", " << int(t[2]) << "}, bottom_colour = {" << int(b[0]) << ", "
                  << int(b[1]) << ", " << int(b[2]) << "}},\n";
            }
            out << "        },\n";
        }

        void WriteSky(std::ostringstream& out, const SnowboardExe::Sky& sky){
            out << "    -- The sky, on a screen of 320 by 240 pixels; the panorama is only in the story.\n"
              << "    sky = {\n        panorama = {";
            for (size_t i = 0; i < sky.panorama.size(); ++ i) out << (i > 0 ? ", " : "") << '"' << sky.panorama[i] << '"';
            out << "},\n        panorama_width = " << sky.panorama_width << ",\n        angle_shift = " << sky.angle_shift
              << ",\n        panorama_top = " << sky.panorama_top << ",\n        strip_width = " << sky.strip_width
              << ",\n        strip_height = " << sky.strip_height << ",\n        band_offset = " << sky.band_offset
              << ",\n";
            WriteBands(out, "story_bands", sky.story_bands);
            WriteBands(out, "gold_saucer_bands", sky.gold_saucer_bands);
            out << "        clear = {" << sky.clear[0] << ", " << sky.clear[1] << ", " << sky.clear[2] << "},\n    },\n";
        }

        void WriteCourse(std::ostringstream& out, const char* name, const SnowboardExe::Course& course){
            using namespace SnowboardExe;
            out << "    " << name << " = {\n        pole = " << course.pole << ",\n        blocks = {\n";
            for (const Block& block : course.blocks){
                out << "            {";
                WriteList(out, "header", block.header, [](const int v){return std::vector<int>{v};});
                out << ",\n                ";
                WriteList(out, "points", block.points, [](const Point& p){return std::vector<int>{p.x, p.y, p.z};});
                out << ",\n                ";
                WriteList(out, "measures", block.points, [](const Point& p){return std::vector<int>{p.w};});
                out << ",\n                ";
                WriteList(out, "colours", block.colours, [](const std::array<uint8_t, 3>& c){
                    return std::vector<int>{c[0], c[1], c[2]};
                });
                out << ",\n                ";
                WriteList(out, "triangles", block.triangles, [](const std::array<uint8_t, 3>& t){
                    return std::vector<int>{t[0], t[1], t[2]};
                });
                out << ",\n                ";
                WriteList(out, "ground", block.ground, [](const uint8_t g){return std::vector<int>{g};});
                out << "},\n";
            }
            out << "        },\n        tracks = {\n";
            for (const Track& track : course.tracks){
                out << "            {previous = " << track.previous << ", next = {" << track.next[0] << ", "
                  << track.next[1] << "}, closed = " << (track.closed ? "true" : "false") << ",\n                ";
                const auto& p = track.placements;
                WriteList(out, "blocks", p, [](const Placement& b){return std::vector<int>{b.block};});
                out << ",\n                ";
                WriteList(out, "positions", p, [](const Placement& b){
                    return std::vector<int>{b.position.x, b.position.y, b.position.z};
                });
                out << ",\n                ";
                WriteList(out, "yaws", p, [](const Placement& b){return std::vector<int>{b.yaw};});
                out << ",\n                ";
                WriteList(out, "scenery", p, [](const Placement& b){
                    return std::vector<int>{b.scenery[0], b.scenery[1], b.scenery[2], b.scenery[3]};
                });
                out << ",\n                ";
                WriteList(out, "flags", p, [](const Placement& b){return std::vector<int>{b.flags};});
                out << ",\n                ";
                WriteList(out, "ahead", p, [](const Placement& b){return std::vector<int>{b.ahead};});
                out << "},\n";
            }
            out << "        },\n    },\n";
        }

        std::string ReadName(const ExeImage& exe, const uint32_t address);

        std::vector<SnowboardExe::Band> ReadBands(const ExeImage& exe, const uint32_t count_operand, const uint32_t list_operand){
            const uint32_t count = ReadDword(exe, count_operand);
            if (count > MAX_BANDS) Fail();
            const uint32_t list = ReadDword(exe, list_operand);
            std::vector<SnowboardExe::Band> bands;
            for (uint32_t i = 0; i < count; ++ i){
                const uint32_t entry = list + i * BAND_SIZE;
                SnowboardExe::Band band;
                band.top = ReadShort(exe, entry);
                band.height = ReadShort(exe, entry + 2);
                for (uint32_t c = 0; c < 3; ++ c){
                    band.top_colour[c] = ReadByte(exe, entry + 4 + c);
                    band.bottom_colour[c] = ReadByte(exe, entry + 8 + c);
                }
                bands.push_back(band);
            }
            return bands;
        }

        SnowboardExe::Sky ReadSky(const ExeImage& exe){
            SnowboardExe::Sky sky;
            sky.angle_shift = ReadByte(exe, SKY_SHIFT);
            sky.panorama_top = -static_cast<int>(ReadByte(exe, SKY_TOP));
            sky.panorama_width = static_cast<int>(ReadDword(exe, SKY_WIDTH));
            const uint32_t strip = ReadDword(exe, SKY_STRIP);
            sky.strip_width = static_cast<int>(strip & 0xFFFF);
            sky.strip_height = static_cast<int>(strip >> 16);
            sky.band_offset = ReadByte(exe, SKY_BAND_OFFSET);
            if (sky.angle_shift > 8 || sky.panorama_width <= 0 || sky.panorama_width > 0x1000 || sky.strip_width <= 0
              || sky.strip_height <= 0)
                Fail();
            sky.story_bands = ReadBands(exe, SKY_STORY_COUNT, SKY_STORY_BANDS);
            sky.gold_saucer_bands = ReadBands(exe, SKY_GOLD_SAUCER_COUNT, SKY_GOLD_SAUCER_BANDS);
            for (const uint32_t operand : PANORAMA) sky.panorama.push_back(ReadName(exe, ReadDword(exe, operand)));
            for (size_t c = 0; c < 3; ++ c){
                const uint32_t bits = ReadDword(exe, CLEAR[c]);
                float value = 0;
                std::memcpy(&value, &bits, sizeof(value));
                if (!(value >= 0 && value <= 1)) Fail();
                sky.clear[c] = value;
            }
            return sky;
        }

        float ReadConstant(const ExeImage& exe, const Constant& constant){
            const uint32_t bits = ReadDword(exe, constant.operand);
            float value = 0;
            switch (constant.kind){
                case BYTE: return static_cast<float>(bits & 0xFF);
                case SIGNED_BYTE: return static_cast<float>(static_cast<int8_t>(bits & 0xFF));
                case WORD: return static_cast<float>(static_cast<int16_t>(bits & 0xFFFF));
                case DWORD: return static_cast<float>(static_cast<int32_t>(bits));
                case FLOAT: std::memcpy(&value, &bits, sizeof(value)); break;
                case FLOAT_AT:{
                    const uint32_t pointed = ReadDword(exe, bits);
                    std::memcpy(&value, &pointed, sizeof(value));
                    break;
                }
            }
            if (!std::isfinite(value)) Fail();
            return value;
        }

        SnowboardExe::Ride ReadRide(const ExeImage& exe){
            SnowboardExe::Ride ride;
            for (const Constant& constant : CONSTANTS) ride.constants.push_back({constant.name, ReadConstant(exe, constant)});
            // The states are as many as the functions in the list, which point into the code of the minigame.
            const uint32_t functions = ReadDword(exe, STATE_FUNCTIONS);
            uint32_t states = 0;
            while (states < MAX_STATES){
                const uint32_t function = ReadDword(exe, functions + states * 4);
                if (function < CODE_START || function >= CODE_END) break;
                ++ states;
            }
            if (states == 0) Fail();
            const uint32_t regions = ReadDword(exe, REGIONS);
            for (uint32_t i = 0; i < BLOCK_KINDS * REGIONS_PER_KIND; ++ i) ride.regions.push_back(ReadByte(exe, regions + i));
            const uint32_t bounces = ReadDword(exe, BOUNCES);
            const uint32_t bounce_stride = ReadByte(exe, BOUNCE_STRIDE);
            for (uint32_t i = 0; i < states * bounce_stride; ++ i) ride.bounces.push_back(ReadByte(exe, bounces + i));
            const uint32_t surface_sounds = ReadDword(exe, SURFACE_SOUNDS);
            for (uint32_t i = 0; i < states; ++ i) ride.sounds.push_back(static_cast<uint16_t>(ReadShort(exe, surface_sounds + i * 2)));
            const uint32_t camera_modes = ReadDword(exe, CAMERA_MODES);
            for (uint32_t i = 0; i < states; ++ i) ride.camera_modes.push_back(ReadByte(exe, camera_modes + i));
            // The state 0 keeps its state, as do the states past the table.
            const uint32_t goal_cases = ReadDword(exe, GOAL_CASES);
            const uint32_t goal_jumps = ReadDword(exe, GOAL_JUMPS);
            const uint32_t goal_last = ReadByte(exe, GOAL_LAST_CASE);
            for (uint32_t state = 0; state < states; ++ state){
                int goal = -1;
                if (state >= 1 && state - 1 <= goal_last){
                    const uint32_t target = ReadDword(exe, goal_jumps + ReadByte(exe, goal_cases + state - 1) * 4);
                    if (target == GOAL_COAST) goal = 0;
                    else if (target == GOAL_STOP) goal = 1;
                }
                ride.goal_states.push_back(goal);
            }
            const uint32_t buttons = ReadDword(exe, SCRIPT_BUTTONS);
            for (uint32_t i = 0; i < SCRIPT_BUTTON_COUNT; ++ i)
                ride.script_buttons.push_back(static_cast<uint16_t>(ReadShort(exe, buttons + i * 2)));
            const uint32_t base = ReadDword(exe, BASE);
            for (uint32_t row = 0; row < 3; ++ row){
                for (uint32_t column = 0; column < 3; ++ column){
                    const uint32_t bits = ReadDword(exe, base + (row * 4 + column) * 4);
                    std::memcpy(&ride.base[row * 3 + column], &bits, sizeof(float));
                }
            }
            const uint32_t tables = ReadDword(exe, RIDER_TABLES);
            const uint32_t table_size = ReadByte(exe, RIDER_TABLE_SIZE);
            const uint32_t script_size = 4u << ReadByte(exe, SCRIPT_SHIFT);
            if (script_size > MAX_SCRIPT * 4 || table_size < (RIDER_TABLE_POSES + 1) * 4) Fail();
            const uint32_t rider_poses = ReadDword(exe, RIDER_POSES);
            for (uint32_t r = 0; r < MAX_RIDERS && ReadDword(exe, rider_poses + r * 4) != 0; ++ r){
                const uint32_t table = tables + r * table_size;
                SnowboardExe::Rider rider;
                const uint32_t scripts = ReadDword(exe, table);
                for (uint32_t state = 0; state < states; ++ state){
                    std::vector<std::array<uint8_t, 4>> script;
                    for (uint32_t i = 0; i < script_size; i += 4){
                        const uint32_t address = scripts + state * script_size + i;
                        script.push_back({
                          ReadByte(exe, address), ReadByte(exe, address + 1), ReadByte(exe, address + 2),
                          ReadByte(exe, address + 3)
                        });
                    }
                    rider.scripts.push_back(script);
                }
                for (uint32_t i = 0; i < RIDER_TABLE_POSES; ++ i)
                    rider.poses.push_back(static_cast<int>(ReadDword(exe, table + 4 + i * 4)));
                ride.riders.push_back(rider);
            }
            if (ride.riders.empty()) Fail();
            return ride;
        }

        void WriteBytes(std::ostringstream& out, const char* name, const std::vector<uint8_t>& bytes){
            out << "        ";
            WriteList(out, name, bytes, [](const uint8_t b){return std::vector<int>{b};});
            out << ",\n";
        }

        void WriteRide(std::ostringstream& out, const SnowboardExe::Ride& ride){
            out << "    -- How the riders ride: tables and numbers of the code of ff7.exe.\n    ride = {\n";
            WriteBytes(out, "regions", ride.regions);
            WriteBytes(out, "bounces", ride.bounces);
            WriteBytes(out, "camera_modes", ride.camera_modes);
            out << "        ";
            WriteList(out, "sounds", ride.sounds, [](const int b){return std::vector<int>{b};});
            out << ",\n";
            out << "        ";
            WriteList(out, "script_buttons", ride.script_buttons, [](const int b){return std::vector<int>{b};});
            out << ",\n        ";
            WriteList(out, "goal_states", ride.goal_states, [](const int b){return std::vector<int>{b};});
            out << ",\n        base = {";
            for (size_t i = 0; i < ride.base.size(); ++ i) out << (i > 0 ? ", " : "") << ride.base[i];
            out << "},\n        riders = {\n";
            for (const SnowboardExe::Rider& rider : ride.riders){
                out << "            {";
                WriteList(out, "poses", rider.poses, [](const int p){return std::vector<int>{p};});
                out << ", scripts = {\n";
                for (const auto& script : rider.scripts){
                    // The script ends at the last instruction that isn't empty.
                    size_t length = script.size();
                    while (length > 0 && script[length - 1] == std::array<uint8_t, 4>{}) -- length;
                    out << "                {";
                    for (size_t i = 0; i < length; ++ i){
                        for (size_t b = 0; b < 4; ++ b) out << (i + b > 0 ? ", " : "") << int(script[i][b]);
                    }
                    out << "},\n";
                }
                out << "            }},\n";
            }
            out << "        },\n        constants = {\n";
            for (const auto& constant : ride.constants)
                out << "            " << constant.first << " = " << constant.second << ",\n";
            out << "        },\n    },\n";
        }

        void WriteHud(std::ostringstream& out, const SnowboardExe::Hud& hud){
            const auto value = [](const int v){return std::vector<int>{v};};
            out << "    -- The time and the speed written over the race, in the font of the minigame (texts are codes of\n"
              "    -- its glyphs), on a screen of screen_width by screen_height.\n    hud = {\n        texture = \""
              << hud.texture << "\",\n        screen_width = " << hud.screen_width << ",\n        screen_height = "
              << hud.screen_height << ",\n        glyphs = {\n";
            for (const SnowboardExe::Glyph& glyph : hud.glyphs){
                out << "            [" << glyph.code << "] = {u = " << glyph.u << ", v = " << glyph.v << ", width = "
                  << glyph.width << ", height = " << glyph.height << "},\n";
            }
            out << "        },\n        space = " << hud.space << ",\n        overlap = " << hud.overlap
              << ",\n        mark_first = " << hud.mark_first << ",\n        mark_last = " << hud.mark_last
              << ",\n        mark_x = " << hud.mark_x << ",\n        mark_y = " << hud.mark_y << ",\n        ";
            const std::pair<const char*, const std::vector<int>*> texts[] = {
                {"time_label", &hud.time_label}, {"time_text", &hud.time_text}, {"no_time_text", &hud.no_time_text},
                {"best_label", &hud.best_label}, {"best_text", &hud.best_text}, {"no_best_text", &hud.no_best_text},
                {"speed_text", &hud.speed_text}
            };
            for (const auto& text : texts){
                WriteList(out, text.first, *text.second, value);
                out << ",\n        ";
            }
            out << "time_x = " << hud.time_x << ",\n        time_y = " << hud.time_y << ",\n        time_digits_x = "
              << hud.time_digits_x << ",\n        time_digit = " << hud.time_digit << ",\n        best_y = "
              << hud.best_y << ",\n        best_digit = " << hud.best_digit << ",\n        speed_x = " << hud.speed_x
              << ",\n        speed_y = " << hud.speed_y << ",\n        speed_digit = " << hud.speed_digit
              << ",\n        speed_scale = " << hud.speed_scale << ",\n        speed_shift = " << hud.speed_shift
              << ",\n    },\n";
        }

        /** A file name, in lower case and without extension. */
        std::string ReadName(const ExeImage& exe, const uint32_t address){
            std::string name;
            for (uint32_t i = 0; i < MAX_NAME; ++ i){
                const char c = static_cast<char>(ReadByte(exe, address + i));
                if (c == '\0') return name.substr(0, name.find('.'));
                if (!std::isalnum(static_cast<unsigned char>(c)) && c != '.' && c != '_')
                    throw std::runtime_error("ff7.exe doesn't have the names of the textures of the snowboard minigame");
                name += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
            throw std::runtime_error("ff7.exe doesn't have the names of the textures of the snowboard minigame");
        }
    }

    bool IsKnownVersion(const ExeImage& exe){
        const ExeImage::Section* section = Find(exe, CODE_START, CODE_END - CODE_START);
        if (section == nullptr) return false;
        uint32_t hash = 0x811c9dc5;
        for (uint32_t address = CODE_START; address < CODE_END; ++ address)
            hash = (hash ^ section->data[address - section->address]) * 0x01000193;
        return hash == CODE_HASH;
    }

    Tables ReadTables(const ExeImage& exe){
        Tables tables;
        const uint32_t list = ReadDword(exe, TEXTURE_LIST);
        const uint32_t size = ReadByte(exe, TEXTURE_SIZE);
        const uint32_t count = ReadByte(exe, TEXTURE_COUNT);
        if (count > MAX_TEXTURES) throw std::runtime_error("ff7.exe has too many textures for the snowboard minigame");
        const uint32_t special_first = ReadByte(exe, SPECIAL_FIRST);
        const uint32_t special_last = ReadByte(exe, SPECIAL_LAST);
        for (uint32_t i = 0; i < count; ++ i){
            const uint32_t entry = list + i * size;
            Texture texture;
            texture.special = i >= special_first && i <= special_last;
            texture.name = ReadName(exe, ReadDword(exe, entry + TEXTURE_NAME));
            texture.bits = 4 << ReadDword(exe, entry + TEXTURE_DEPTH);
            texture.x = static_cast<int>(ReadDword(exe, entry + TEXTURE_RECTANGLE));
            texture.y = static_cast<int>(ReadDword(exe, entry + TEXTURE_RECTANGLE + 4));
            texture.width = static_cast<int>(ReadDword(exe, entry + TEXTURE_RECTANGLE + 8));
            texture.height = static_cast<int>(ReadDword(exe, entry + TEXTURE_RECTANGLE + 12));
            tables.textures.push_back(texture);
        }
        tables.story = ReadCourse(exe, STORY);
        tables.gold_saucer = ReadCourse(exe, GOLD_SAUCER);
        const uint32_t poles = ReadByte(exe, POLE_COUNT);
        if (poles > MAX_POLES) Fail();
        const uint32_t pole_points = ReadDword(exe, POLE_POINTS);
        for (uint32_t i = 0; i < poles; ++ i){
            const int point = ReadShort(exe, pole_points + 2 * i);
            if (point < 0 || static_cast<size_t>(point) >= Block::POINTS) Fail();
            tables.pole_points.push_back(point);
        }
        tables.sky = ReadSky(exe);
        return tables;
    }

    namespace{

        /** A text of the font, which ends with 0. */
        std::vector<int> ReadText(const ExeImage& exe, const uint32_t address){
            std::vector<int> text;
            for (uint32_t i = 0; i < MAX_TEXT; ++ i){
                const uint8_t code = ReadByte(exe, address + i);
                if (code == 0) return text;
                text.push_back(code);
            }
            Fail();
        }

        int SignedByte(const ExeImage& exe, const uint32_t address){
            return static_cast<int8_t>(ReadByte(exe, address));
        }

        SnowboardExe::Hud ReadHud(const ExeImage& exe){
            SnowboardExe::Hud hud;
            hud.texture = ReadName(exe, ReadDword(exe, HUD_TEXTURE));
            hud.screen_width = static_cast<int>(ReadDword(exe, HUD_SCREEN_WIDTH));
            hud.screen_height = static_cast<int>(ReadDword(exe, HUD_SCREEN_HEIGHT));
            if (hud.screen_width <= 0 || hud.screen_height <= 0 || hud.screen_width > 4096 || hud.screen_height > 4096)
                Fail();
            // Each glyph has a byte for u and one for v, then 16 bits of width and 16 of height. The codes the
            // texts don't use have nothing there, or what isn't a glyph of the texture.
            const uint32_t glyphs = ReadDword(exe, HUD_GLYPHS);
            for (int code = FIRST_GLYPH; code <= LAST_GLYPH; ++ code){
                const uint32_t entry = glyphs + static_cast<uint32_t>(code - FIRST_GLYPH) * 8;
                SnowboardExe::Glyph glyph;
                glyph.code = code;
                glyph.u = ReadByte(exe, entry);
                glyph.v = ReadByte(exe, entry + 1);
                const uint32_t size = ReadDword(exe, entry + 4);
                glyph.width = static_cast<int>(size & 0xFFFF);
                glyph.height = static_cast<int>(size >> 16);
                if (glyph.width == 0 || glyph.height == 0 || glyph.u + glyph.width > 256 || glyph.v + glyph.height > 256)
                    continue;
                hud.glyphs.push_back(glyph);
            }
            if (hud.glyphs.empty()) Fail();
            hud.space = SignedByte(exe, HUD_SPACE);
            hud.overlap = - SignedByte(exe, HUD_OVERLAP);
            hud.mark_first = ReadByte(exe, HUD_MARK_FIRST);
            hud.mark_last = ReadByte(exe, HUD_MARK_LAST);
            hud.mark_x = SignedByte(exe, HUD_MARK_X);
            hud.mark_y = SignedByte(exe, HUD_MARK_Y);
            hud.time_label = ReadText(exe, ReadDword(exe, HUD_TIME_LABEL));
            hud.time_x = SignedByte(exe, HUD_TIME_X);
            hud.time_y = SignedByte(exe, HUD_TIME_Y);
            hud.time_digits_x = SignedByte(exe, HUD_TIME_DIGITS_X);
            hud.time_text = ReadText(exe, ReadDword(exe, HUD_TIME_TEXT));
            hud.no_time_text = ReadText(exe, ReadDword(exe, HUD_NO_TIME_TEXT));
            hud.time_digit = SignedByte(exe, HUD_TIME_DIGIT);
            hud.best_label = ReadText(exe, ReadDword(exe, HUD_BEST_LABEL));
            hud.best_y = SignedByte(exe, HUD_BEST_Y);
            hud.best_text = ReadText(exe, ReadDword(exe, HUD_BEST_TEXT));
            hud.no_best_text = ReadText(exe, ReadDword(exe, HUD_NO_BEST_TEXT));
            hud.best_digit = SignedByte(exe, HUD_BEST_DIGIT);
            hud.speed_text = ReadText(exe, ReadDword(exe, HUD_SPEED_TEXT));
            hud.speed_x = static_cast<int>(ReadDword(exe, HUD_SPEED_X)) - SignedByte(exe, HUD_SPEED_DIGITS_X);
            hud.speed_y = SignedByte(exe, HUD_SPEED_Y);
            hud.speed_digit = SignedByte(exe, HUD_SPEED_DIGIT);
            hud.speed_scale = static_cast<int>(ReadDword(exe, HUD_SPEED_SCALE));
            hud.speed_shift = ReadByte(exe, HUD_SPEED_SHIFT);
            // The time has two digits of minutes, two of seconds and three of thousandths, and the speed three
            // digits after its first code (0x7235aa, 0x72373d).
            if (hud.time_text.size() < 8 || hud.best_text.size() < 8 || hud.speed_text.size() < 5 || hud.speed_shift > 31)
                Fail();
            return hud;
        }
    }

    namespace{

        /** Operands of the waits after the goal (0x71aecf) and before the menu (0x719e98). */
        const uint32_t RESULT_GOAL_WAIT = 0x71af20;
        const uint32_t RESULT_MENU_WAIT = 0x719ef5;
        /** Operands of the window of the result (0x72542c) and of its texture (0x722d4b). */
        const uint32_t RESULT_WINDOW_TEXTURE = 0x722db5;
        const uint32_t RESULT_WINDOW_X = 0x725495;
        const uint32_t RESULT_WINDOW_STEP_X = 0x725493;
        const uint32_t RESULT_WINDOW_Y = 0x725484;
        const uint32_t RESULT_WINDOW_STEP_Y = 0x725482;
        const uint32_t RESULT_WINDOW_STEP_WIDTH = 0x725478;
        const uint32_t RESULT_WINDOW_STEP_HEIGHT = 0x72546e;
        const uint32_t RESULT_WINDOW_SHIFT = 0x72544c;
        const uint32_t RESULT_WINDOW_MAX = 0x725453;
        /** Operands of the lines of the result (0x72542c) and of its numbers (0x72578e). */
        const uint32_t RESULT_LINE_START = 0x7254a7;
        const uint32_t RESULT_LINE_SHIFT = 0x7254b6;
        const uint32_t RESULT_LINES = 0x7254c4;
        const uint32_t RESULT_FIRST_LINE_Y = 0x725523;
        const uint32_t RESULT_LINE_Y[] = {0x72558f, 0x725604, 0x725686, 0x7256fd};
        const uint32_t RESULT_LABEL_X = 0x725525;
        const uint32_t RESULT_LABELS = 0x725532;
        const uint32_t RESULT_NUMBER_X = 0x725544;
        const uint32_t RESULT_NUMBER_OFFSET = 0x72582c;
        const uint32_t RESULT_NUMBER_TEXT = 0x725798;
        const uint32_t RESULT_DIGIT = 0x725809;
        const uint32_t RESULT_SUFFIX_X = 0x725566;
        const uint32_t RESULT_SUFFIXES = 0x725573;
        /** Operands of the colour that blinks (0x7247ac). */
        const uint32_t BLINK_MASK = 0x7247c2;
        const uint32_t BLINK_HALF = 0x7247c9;
        const uint32_t BLINK_TOP = 0x7247cd;
        const uint32_t BLINK_SHIFT = 0x7247dc;
        const uint32_t BLINK_BASE = 0x7247de;
        /**
         * Operands of the states of the rider by the total (0x719e98): the least totals and their states, and
         * for the last two, the state of the lowest totals and what the one before adds to it.
         */
        const std::pair<uint32_t, uint32_t> RIDER_STATES[] = {{0x719f08, 0x719f0e}, {0x719f20, 0x719f26}, {0x719f37, 0x719f3d}};
        const uint32_t RIDER_LAST_LEAST = 0x719f51;
        const uint32_t RIDER_LAST_ADD = 0x719f58;
        const uint32_t RIDER_LOWEST_STATE = 0x719f5b;
        /** Operands of the pictures by the total (0x720293), of their list (0x725193) and of their textures. */
        const std::pair<uint32_t, uint32_t> STAMPS[] = {{0x7202b9, 0x7202bd}, {0x7202c6, 0x7202ca}, {0x7202d3, 0x7202d7}};
        const uint32_t LOWEST_STAMP = 0x7202de;
        const uint32_t PICTURES = 0x7251c7;
        const uint32_t PICTURE_SIZE = 0x7251c4;
        const uint32_t PICTURE_COUNT = 0x7251b8;
        /** Where 0x722d4b keeps the textures of the pictures, and the names it loads them from. */
        const std::pair<uint32_t, uint32_t> PICTURE_TEXTURES[] = {{0x723020, 0x72300b}, {0x72303c, 0x723027}};
        /** Operands of the menus (0x723888) and of the menu after the result (0x723a24). */
        const uint32_t MENUS = 0x723899;
        const uint32_t MENU_SIZE = 0x723897;
        const uint32_t RESULT_MENU = 0x723a31;
        const uint32_t MENU_SPACING = 0x7238e8;
        const uint32_t MENU_CURSOR = 0x72395e;
        const uint32_t MENU_CURSOR_X = 0x72395b;
        /** Operands of the ranking of the time attack (0x725840). */
        const uint32_t RANK_SHIFT = 0x725883;
        const uint32_t RANK_MAX = 0x72588a;
        const uint32_t RANK_HEIGHT_STEP = 0x7258a5;
        const uint32_t RANK_WIDTH_SHIFT = 0x7258af;
        const uint32_t RANK_Y_STEP = 0x7258b9;
        const uint32_t RANK_Y = 0x7258bb;
        const uint32_t RANK_X_SHIFT = 0x7258ca;
        const uint32_t RANK_X = 0x7258cc;
        const uint32_t RANK_START = 0x7258e0;
        const uint32_t RANK_ROW_SHIFT = 0x7258e3;
        const uint32_t RANK_ROWS = 0x7258ea;
        const uint32_t RANK_LETTER_BASE = 0x725903;
        const uint32_t RANK_LETTER_ADDRESS = 0x725905;
        const uint32_t RANK_HEADER_Y = 0x725913;
        const uint32_t RANK_HEADER_X = 0x725915;
        const uint32_t RANK_HEADER = 0x72591a;
        const uint32_t RANK_ROW_Y[] = {0x72597f, 0x7259d3, 0x725a27, 0x725a7b, 0x725acc};
        const uint32_t RANK_LABEL_X = 0x725984;
        const uint32_t RANK_TIME_X = 0x7259a5;
        const uint32_t RANK_LABELS = 0x72598e;
        const uint32_t TA_MENU_WAIT = 0x71a024;
        const uint32_t TA_POINTS_TOP = 0x71a049;
        const uint32_t TA_STATE_TOP = 0x71a04f;
        const uint32_t TA_POINTS_MID = 0x71a062;
        const uint32_t TA_STATE_DIFFERENCE = 0x71a069;
        const uint32_t TA_STATE_BASE = 0x71a06c;
        const uint32_t MAX_MENU_ITEMS = 8;
        const uint32_t PAUSE_PAGES = 5;
        const uint32_t MAX_PICTURES = 64;

        SnowboardExe::Results ReadResults(const ExeImage& exe){
            SnowboardExe::Results results;
            results.goal_wait = static_cast<int>(ReadDword(exe, RESULT_GOAL_WAIT));
            results.menu_wait = ReadByte(exe, RESULT_MENU_WAIT);
            results.window_texture = ReadName(exe, ReadDword(exe, RESULT_WINDOW_TEXTURE));
            results.window_x = static_cast<int>(ReadDword(exe, RESULT_WINDOW_X));
            results.window_step_x = ReadByte(exe, RESULT_WINDOW_STEP_X);
            results.window_y = static_cast<int>(ReadDword(exe, RESULT_WINDOW_Y));
            results.window_step_y = ReadByte(exe, RESULT_WINDOW_STEP_Y);
            results.window_step_width = ReadByte(exe, RESULT_WINDOW_STEP_WIDTH);
            results.window_step_height = ReadByte(exe, RESULT_WINDOW_STEP_HEIGHT);
            results.window_shift = ReadByte(exe, RESULT_WINDOW_SHIFT);
            results.window_max = static_cast<int>(ReadDword(exe, RESULT_WINDOW_MAX));
            results.line_start = ReadByte(exe, RESULT_LINE_START);
            results.line_shift = ReadByte(exe, RESULT_LINE_SHIFT);
            const uint32_t lines = ReadByte(exe, RESULT_LINES);
            if (lines != 1 + sizeof(RESULT_LINE_Y) / sizeof(RESULT_LINE_Y[0]) || results.window_shift > 16) Fail();
            results.line_y.push_back(SignedByte(exe, RESULT_FIRST_LINE_Y));
            for (const uint32_t y : RESULT_LINE_Y) results.line_y.push_back(static_cast<int>(ReadDword(exe, y)));
            results.label_x = static_cast<int>(ReadDword(exe, RESULT_LABEL_X));
            results.number_x = static_cast<int>(ReadDword(exe, RESULT_NUMBER_X)) - ReadByte(exe, RESULT_NUMBER_OFFSET);
            results.suffix_x = static_cast<int>(ReadDword(exe, RESULT_SUFFIX_X));
            results.digit = ReadByte(exe, RESULT_DIGIT);
            results.number_text = ReadText(exe, ReadDword(exe, RESULT_NUMBER_TEXT));
            const uint32_t labels = ReadDword(exe, RESULT_LABELS);
            const uint32_t suffixes = ReadDword(exe, RESULT_SUFFIXES);
            for (uint32_t i = 0; i < lines; ++ i){
                results.labels.push_back(ReadText(exe, ReadDword(exe, labels + i * 4)));
                results.suffixes.push_back(ReadText(exe, ReadDword(exe, suffixes + i * 4)));
            }
            // The numbers have three digits (0x72578e).
            if (results.number_text.size() < 3) Fail();
            results.blink_mask = ReadByte(exe, BLINK_MASK);
            results.blink_half = ReadByte(exe, BLINK_HALF);
            results.blink_top = static_cast<int>(ReadDword(exe, BLINK_TOP));
            results.blink_shift = ReadByte(exe, BLINK_SHIFT);
            results.blink_base = static_cast<int>(ReadDword(exe, BLINK_BASE));
            for (const auto& state : RIDER_STATES)
                results.rider_states.emplace_back(ReadByte(exe, state.first), static_cast<int>(ReadDword(exe, state.second)));
            const int lowest = ReadByte(exe, RIDER_LOWEST_STATE);
            results.rider_states.emplace_back(ReadByte(exe, RIDER_LAST_LEAST), lowest + SignedByte(exe, RIDER_LAST_ADD));
            results.rider_states.emplace_back(std::numeric_limits<int>::min(), lowest);
            for (const auto& stamp : STAMPS)
                results.stamps.emplace_back(ReadByte(exe, stamp.first), static_cast<int>(ReadDword(exe, stamp.second)));
            results.stamps.emplace_back(std::numeric_limits<int>::min(), static_cast<int>(ReadDword(exe, LOWEST_STAMP)));
            const uint32_t pictures = ReadDword(exe, PICTURES);
            const uint32_t picture_size = ReadByte(exe, PICTURE_SIZE);
            const uint32_t picture_count = ReadByte(exe, PICTURE_COUNT);
            if (picture_count > MAX_PICTURES || picture_size < 0x24) Fail();
            for (uint32_t i = 0; i < picture_count; ++ i){
                const uint32_t entry = pictures + i * picture_size;
                SnowboardExe::Picture picture;
                picture.x = static_cast<int32_t>(ReadDword(exe, entry));
                picture.y = static_cast<int32_t>(ReadDword(exe, entry + 4));
                picture.width = static_cast<int32_t>(ReadDword(exe, entry + 8));
                picture.height = static_cast<int32_t>(ReadDword(exe, entry + 12));
                float* places[] = {&picture.u0, &picture.v0, &picture.u1, &picture.v1};
                for (uint32_t p = 0; p < 4; ++ p){
                    const uint32_t bits = ReadDword(exe, entry + 16 + p * 4);
                    std::memcpy(places[p], &bits, sizeof(float));
                }
                const uint32_t texture = ReadDword(exe, entry + 32);
                for (const auto& known : PICTURE_TEXTURES){
                    if (ReadDword(exe, known.first) == texture)
                        picture.texture = ReadName(exe, ReadDword(exe, ReadDword(exe, known.second)));
                }
                results.pictures.push_back(picture);
            }
            for (const auto& stamp : results.stamps){
                if (stamp.second < 0 || stamp.second >= static_cast<int>(results.pictures.size())
                  || results.pictures[stamp.second].texture.empty()) Fail();
            }
            const uint32_t menu = ReadDword(exe, MENUS) + ReadByte(exe, RESULT_MENU) * ReadByte(exe, MENU_SIZE);
            results.menu_x = ReadShort(exe, menu);
            results.menu_y = ReadShort(exe, menu + 2);
            const int items = ReadShort(exe, menu + 4);
            if (items <= 0 || items > static_cast<int>(MAX_MENU_ITEMS)) Fail();
            for (uint32_t i = 0; i < 4; ++ i) results.menu_window[i] = ReadShort(exe, menu + 6 + i * 2);
            const uint32_t texts = ReadDword(exe, menu + 16);
            for (int i = 0; i < items; ++ i) results.menu_items.push_back(ReadText(exe, ReadDword(exe, texts + i * 4)));
            // The pause shows the first menu of the table.
            const uint32_t pause = ReadDword(exe, MENUS);
            results.pause_x = ReadShort(exe, pause);
            results.pause_y = ReadShort(exe, pause + 2);
            const int pause_count = ReadShort(exe, pause + 4);
            if (pause_count <= 0 || pause_count > static_cast<int>(MAX_MENU_ITEMS)) Fail();
            for (uint32_t i = 0; i < 4; ++ i) results.pause_window[i] = ReadShort(exe, pause + 6 + i * 2);
            const uint32_t pause_texts = ReadDword(exe, pause + 16);
            for (int i = 0; i < pause_count; ++ i)
                results.pause_items.push_back(ReadText(exe, ReadDword(exe, pause_texts + i * 4)));
            for (uint32_t page = 0; page < PAUSE_PAGES; ++ page){
                const uint32_t entry = pause + page * ReadByte(exe, MENU_SIZE);
                SnowboardExe::Results::Page item;
                item.x = ReadShort(exe, entry);
                item.y = ReadShort(exe, entry + 2);
                const int count = ReadShort(exe, entry + 4);
                if (count <= 0 || count > static_cast<int>(MAX_MENU_ITEMS)) Fail();
                for (uint32_t i = 0; i < 4; ++ i) item.window[i] = ReadShort(exe, entry + 6 + i * 2);
                const uint32_t texts = ReadDword(exe, entry + 16);
                for (int i = 0; i < count; ++ i) item.items.push_back(ReadText(exe, ReadDword(exe, texts + i * 4)));
                results.pause_pages.push_back(item);
            }
            results.rank_shift = ReadByte(exe, RANK_SHIFT);
            results.rank_max = static_cast<int>(ReadDword(exe, RANK_MAX));
            results.rank_x = static_cast<int>(ReadDword(exe, RANK_X));
            results.rank_x_shift = ReadByte(exe, RANK_X_SHIFT);
            results.rank_y = static_cast<int>(ReadDword(exe, RANK_Y));
            results.rank_y_step = ReadByte(exe, RANK_Y_STEP);
            results.rank_width_shift = ReadByte(exe, RANK_WIDTH_SHIFT);
            results.rank_height_step = ReadByte(exe, RANK_HEIGHT_STEP);
            results.rank_start = ReadByte(exe, RANK_START);
            results.rank_row_shift = ReadByte(exe, RANK_ROW_SHIFT);
            results.rank_rows = ReadByte(exe, RANK_ROWS);
            const uint32_t header = ReadDword(exe, RANK_HEADER);
            results.rank_header = ReadText(exe, header);
            results.rank_header_x = static_cast<int>(ReadDword(exe, RANK_HEADER_X));
            results.rank_header_y = ReadByte(exe, RANK_HEADER_Y);
            results.rank_letter = static_cast<int>(ReadDword(exe, RANK_LETTER_ADDRESS) - header);
            results.rank_letter_base = ReadByte(exe, RANK_LETTER_BASE);
            results.rank_label_x = static_cast<int>(ReadDword(exe, RANK_LABEL_X));
            results.rank_time_x = static_cast<int>(ReadDword(exe, RANK_TIME_X));
            if (
              results.rank_rows <= 0 || results.rank_rows > static_cast<int>(sizeof(RANK_ROW_Y) / sizeof(RANK_ROW_Y[0]))
              || results.rank_shift > 16 || results.rank_letter < 0
              || results.rank_letter >= static_cast<int>(results.rank_header.size())
            ) Fail();
            const uint32_t rank_labels = ReadDword(exe, RANK_LABELS);
            for (int i = 0; i < results.rank_rows; ++ i){
                results.rank_row_y.push_back(static_cast<int>(ReadDword(exe, RANK_ROW_Y[i])));
                results.rank_labels.push_back(ReadText(exe, ReadDword(exe, rank_labels + i * 4)));
            }
            results.ta_menu_wait = ReadByte(exe, TA_MENU_WAIT);
            results.ta_points_top = ReadByte(exe, TA_POINTS_TOP);
            results.ta_points_mid = ReadByte(exe, TA_POINTS_MID);
            results.ta_state_top = static_cast<int>(ReadDword(exe, TA_STATE_TOP));
            results.ta_state_low = ReadByte(exe, TA_STATE_BASE);
            // The code takes two from it (and with 0xfffffffe, after a decrement that makes it all ones).
            if (SignedByte(exe, TA_STATE_DIFFERENCE) != -2) Fail();
            results.ta_state_mid = results.ta_state_low - 2;
            results.menu_spacing = ReadByte(exe, MENU_SPACING);
            results.cursor = ReadText(exe, ReadDword(exe, MENU_CURSOR));
            results.cursor_x = results.menu_x - ReadByte(exe, MENU_CURSOR_X);
            return results;
        }

        void WriteTexts(std::ostringstream& out, const char* name, const std::vector<std::vector<int>>& texts){
            out << name << " = {";
            for (size_t i = 0; i < texts.size(); ++ i){
                out << (i > 0 ? ", " : "") << "{";
                for (size_t c = 0; c < texts[i].size(); ++ c) out << (c > 0 ? ", " : "") << texts[i][c];
                out << "}";
            }
            out << "}";
        }

        void WriteResults(std::ostringstream& out, const SnowboardExe::Results& r){
            const auto value = [](const int v){return std::vector<int>{v};};
            const auto pair = [](const std::pair<int, int>& p){return std::vector<int>{p.first, p.second};};
            out << "    -- The result of a race in the Gold Saucer and the menu after it, on the screen of the hud, in its\n"
              "    -- font. least_* and the states and stamps they give go in pairs, from the highest.\n    results = {\n"
              << "        goal_wait = " << r.goal_wait << ",\n        menu_wait = " << r.menu_wait
              << ",\n        window_texture = \"" << r.window_texture << "\",\n        window_x = " << r.window_x
              << ",\n        window_y = " << r.window_y << ",\n        window_step_x = " << r.window_step_x
              << ",\n        window_step_y = " << r.window_step_y << ",\n        window_step_width = "
              << r.window_step_width << ",\n        window_step_height = " << r.window_step_height
              << ",\n        window_shift = " << r.window_shift << ",\n        window_max = " << r.window_max
              << ",\n        line_start = " << r.line_start << ",\n        line_shift = " << r.line_shift
              << ",\n        label_x = " << r.label_x << ",\n        number_x = " << r.number_x
              << ",\n        suffix_x = " << r.suffix_x << ",\n        digit = " << r.digit << ",\n        ";
            WriteList(out, "line_y", r.line_y, value);
            out << ",\n        ";
            WriteTexts(out, "labels", r.labels);
            out << ",\n        ";
            WriteTexts(out, "suffixes", r.suffixes);
            out << ",\n        ";
            WriteList(out, "number_text", r.number_text, value);
            out << ",\n        blink_mask = " << r.blink_mask << ",\n        blink_half = " << r.blink_half
              << ",\n        blink_top = " << r.blink_top << ",\n        blink_shift = " << r.blink_shift
              << ",\n        blink_base = " << r.blink_base << ",\n        rider_states = {";
            for (size_t i = 0; i < r.rider_states.size(); ++ i){
                const auto& p = r.rider_states[i];
                out << (i > 0 ? ", " : "") << "{least = ";
                if (p.first == std::numeric_limits<int>::min()) out << "nil"; else out << p.first;
                out << ", state = " << p.second << "}";
            }
            out << "},\n        stamps = {";
            for (size_t i = 0; i < r.stamps.size(); ++ i){
                const auto& p = r.stamps[i];
                out << (i > 0 ? ", " : "") << "{least = ";
                if (p.first == std::numeric_limits<int>::min()) out << "nil"; else out << p.first;
                // The pictures are numbered from 1 in Lua.
                out << ", picture = " << p.second + 1 << "}";
            }
            out << "},\n        pictures = {\n";
            for (const SnowboardExe::Picture& p : r.pictures){
                out << "            {x = " << p.x << ", y = " << p.y << ", width = " << p.width << ", height = "
                  << p.height << ", u0 = " << p.u0 << ", v0 = " << p.v0 << ", u1 = " << p.u1 << ", v1 = " << p.v1
                  << ", texture = \"" << p.texture << "\"},\n";
            }
            out << "        },\n        ";
            WriteTexts(out, "menu_items", r.menu_items);
            out << ",\n        menu_x = " << r.menu_x << ",\n        menu_y = " << r.menu_y << ",\n        menu_spacing = "
              << r.menu_spacing << ",\n        ";
            WriteList(out, "cursor", r.cursor, value);
            out << ",\n        cursor_x = " << r.cursor_x << ",\n        ";
            WriteList(out, "menu_window", r.menu_window, value);
            out << ",\n        ";
            WriteTexts(out, "pause_items", r.pause_items);
            out << ",\n        pause_x = " << r.pause_x << ",\n        pause_y = " << r.pause_y << ",\n        ";
            WriteList(out, "pause_window", r.pause_window, value);
            out << ",\n        pause_pages = {";
            for (size_t i = 0; i < r.pause_pages.size(); ++ i){
                const SnowboardExe::Results::Page& page = r.pause_pages[i];
                out << (i > 0 ? ", " : "") << "{x = " << page.x << ", y = " << page.y << ", ";
                WriteList(out, "window", page.window, value);
                out << ", ";
                WriteTexts(out, "items", page.items);
                out << "}";
            }
            out << "},\n        rank_shift = " << r.rank_shift << ",\n        rank_max = " << r.rank_max
              << ",\n        rank_x = " << r.rank_x << ",\n        rank_x_shift = " << r.rank_x_shift
              << ",\n        rank_y = " << r.rank_y << ",\n        rank_y_step = " << r.rank_y_step
              << ",\n        rank_width_shift = " << r.rank_width_shift << ",\n        rank_height_step = "
              << r.rank_height_step << ",\n        rank_start = " << r.rank_start << ",\n        rank_row_shift = "
              << r.rank_row_shift << ",\n        rank_rows = " << r.rank_rows << ",\n        ";
            WriteList(out, "rank_header", r.rank_header, value);
            out << ",\n        rank_header_x = " << r.rank_header_x << ",\n        rank_header_y = " << r.rank_header_y
              << ",\n        rank_letter = " << r.rank_letter + 1 << ",\n        rank_letter_base = "
              << r.rank_letter_base << ",\n        rank_label_x = " << r.rank_label_x << ",\n        rank_time_x = "
              << r.rank_time_x << ",\n        ";
            WriteList(out, "rank_row_y", r.rank_row_y, value);
            out << ",\n        ";
            WriteTexts(out, "rank_labels", r.rank_labels);
            out << ",\n        ta_menu_wait = " << r.ta_menu_wait << ",\n        ta_points_top = " << r.ta_points_top
              << ",\n        ta_points_mid = " << r.ta_points_mid << ",\n        ta_state_top = " << r.ta_state_top
              << ",\n        ta_state_mid = " << r.ta_state_mid << ",\n        ta_state_low = " << r.ta_state_low
              << ",\n    },\n";
        }

        /** Operands of 0x728c33. */
        const uint32_t PLACE_LAST_U = 0x728c98;
        const uint32_t PLACE_FRAME_WIDTH = 0x728cab;
        const uint32_t PLACE_BELOW_MASK = 0x728ccd;
        const uint32_t PLACE_CORNERS = 0x728ce5;
        const uint32_t PLACE_MIRRORED = 0x728d53;
        const uint32_t PLACE_MIRROR = 0x728d58;
        const uint32_t CORNERS = 4;

        float FloatAt(const ExeImage& exe, const uint32_t address){
            const uint32_t bits = ReadDword(exe, address);
            float value = 0;
            std::memcpy(&value, &bits, sizeof(value));
            return value;
        }

        SnowboardExe::Places ReadPlaces(const ExeImage& exe){
            SnowboardExe::Places places;
            places.last_u = static_cast<int>(ReadDword(exe, PLACE_LAST_U));
            places.frame_width = static_cast<int>(ReadDword(exe, PLACE_FRAME_WIDTH));
            places.below_mask = ReadByte(exe, PLACE_BELOW_MASK);
            const uint32_t corners = ReadDword(exe, PLACE_CORNERS);
            for (uint32_t i = 0; i < CORNERS; ++ i){
                for (uint32_t j = 0; j < 2; ++ j) places.corners[i][j] = FloatAt(exe, corners + i * 8 + j * 4);
            }
            places.mirrored = ReadByte(exe, PLACE_MIRRORED);
            places.mirror = FloatAt(exe, ReadDword(exe, PLACE_MIRROR));
            if (places.frame_width <= 0 || places.last_u <= 0) Fail();
            return places;
        }
    }

    Tables Read(const ExeImage& exe){
        if (!IsKnownVersion(exe))
            throw std::runtime_error("The code of the snowboard minigame in ff7.exe is not of a known version");
        Tables tables = ReadTables(exe);
        tables.ride = ReadRide(exe);
        tables.hud = ReadHud(exe);
        tables.results = ReadResults(exe);
        tables.places = ReadPlaces(exe);
        return tables;
    }

    std::string ToLua(const Tables& tables){
        std::ostringstream out;
        out << "-- The courses of the snowboard minigame, from ff7.exe. Blocks, tracks, points and models are numbered\n"
          "-- from 0; the points are in the units of the PlayStation, with y down. The scenery has four models per\n"
          "-- block (0 for none), and blocks without any have poles at the pole points.\n"
          << "SnowboardData = {\n    ";
        WriteList(out, "pole_points", tables.pole_points, [](const int v){return std::vector<int>{v};});
        out << ",\n";
        WriteCourse(out, "story", tables.story);
        WriteCourse(out, "gold_saucer", tables.gold_saucer);
        WriteSky(out, tables.sky);
        WriteRide(out, tables.ride);
        if (!tables.hud.glyphs.empty()) WriteHud(out, tables.hud);
        if (!tables.results.labels.empty()) WriteResults(out, tables.results);
        out << "}\n";
        return out.str();
    }
}
