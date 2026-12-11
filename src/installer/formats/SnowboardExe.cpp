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
            {"camera_start_yaw", 0x71c32b, FLOAT},
            {"camera_rider_lift", 0x71f668, BYTE},
            {"start_state", 0x71974a, BYTE},
            {"jump_speed", 0x720518, FLOAT_AT}
        };

        /**
         * Operands of the tables of the ride: what is in each region of a block (0x71d855), the effect of hitting
         * an edge (0x722935), how the camera turns in each state (0x71f6d7), the buttons the scripts wait for
         * (0x72055e), the tables of each rider and their size (0x7206ab), the functions of the states, whose
         * number is the number of states (0x7206ab), the turn of the models (0x7206ab), the shift from a state to
         * its script (0x720d5d) and the number of operations of the scripts (0x720d5d).
         */
        const uint32_t REGIONS = 0x71d98a;
        const uint32_t BOUNCES = 0x7229a9;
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
            const uint32_t camera_modes = ReadDword(exe, CAMERA_MODES);
            for (uint32_t i = 0; i < states; ++ i) ride.camera_modes.push_back(ReadByte(exe, camera_modes + i));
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
            WriteList(out, "script_buttons", ride.script_buttons, [](const int b){return std::vector<int>{b};});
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

    Tables Read(const ExeImage& exe){
        if (!IsKnownVersion(exe))
            throw std::runtime_error("The code of the snowboard minigame in ff7.exe is not of a known version");
        Tables tables = ReadTables(exe);
        tables.ride = ReadRide(exe);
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
        out << "}\n";
        return out.str();
    }
}
