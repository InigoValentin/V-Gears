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

#include <cstring>
#include <sstream>
#include <stdexcept>
#include "installer/formats/SubmarineExe.h"

namespace SubmarineExe{

    namespace{

        /** The code of the minigame, and the FNV-1a hash it has in the version the addresses are for. */
        const uint32_t CODE_START = 0x768000;
        const uint32_t CODE_END = 0x798000;
        const uint32_t CODE_HASH = 0x6636b855;

        /**
         * 0x7752e1 sets up a stage: a jump table, at the address of this operand, has the start of the code of each
         * stage, which pushes the second map of the stage (a push, so its operand is one byte after).
         */
        const uint32_t SETUP_TABLE = 0x7754bc;
        const uint32_t SETUP_MAP_OPERAND = 1;
        /**
         * 0x7846b3 copies the points of a stage: its jump table has the start of the code of each stage, whose first
         * instruction sets a pointer to the table of points (its operand is 3 bytes after), and the instruction that
         * adds the address of the table of types to the number of the type, whose operand is 2 bytes after.
         */
        const uint32_t POINTS_TABLE = 0x784a1a;
        const uint32_t POINTS_OPERAND = 3;
        const uint32_t TYPES_INSTRUCTION = 0x784733;
        const uint32_t TYPES_OPERAND = 2;
        /**
         * The first map of each stage is loaded by a move to the register esi (its operand is one byte after), in the
         * code of 0x77571d, in the order of the stages.
         */
        const uint32_t FIRST_MAPS[STAGES] = {0x776f58, 0x779610, 0x77bcc8, 0x77d83a, 0x77ecf8, 0x7805fa};
        const uint32_t FIRST_MAP_OPERAND = 1;
        /**
         * The mesh of the mines, which 0x7907ce gives to its objects: the instructions that set the addresses of the
         * vertices and the triangles (operands 3 bytes after), the one that reads the extra word of a triangle (3 bytes
         * after) and the one that compares the number of triangles (an 8 bit operand, 6 bytes after).
         */
        const uint32_t MESH_VERTICES = 0x790812;
        const uint32_t MESH_TRIANGLES = 0x79081c;
        const uint32_t MESH_EXTRA = 0x7909a7;
        const uint32_t MESH_COUNT = 0x790960;
        const uint32_t MESH_OPERAND = 3;
        const uint32_t MESH_COUNT_OPERAND = 6;
        /**
         * The records of the models: 0x78ff2d adds the address of the table to the model number times 16 (the
         * operand is one byte after the opcode). A record has the addresses of the points (3 shorts and a padding
         * short), the triangles (3 bytes and a padding byte) and the colours (3 words of red, green, blue and a
         * padding byte for each triangle), and the number of triangles plus one.
         */
        const uint32_t MODELS_INSTRUCTION = 0x78ff30;
        const uint32_t MODELS_OPERAND = 1;
        const uint32_t MAX_MODELS = 8;
        const uint32_t MAX_MODEL_TRIANGLES = 512;
        /**
         * The ship: the instructions that read the speed of a gear and the four tables of the controls (their operands
         * are 3 and 4 bytes after; the controls are indexed from -16, so the tables start 32 bytes before), and the
         * numbers that the code of the control and the movement have in its instructions: the name, the address of
         * the instruction, the bytes to the number, its size in bytes and whether it has a sign.
         */
        const uint32_t SPEEDS_INSTRUCTION = 0x78e7a8;
        const uint32_t SPEEDS_OPERAND = 3;
        const uint32_t RESPONSE_INSTRUCTIONS[4] = {0x78ee18, 0x78ee29, 0x78ee3b, 0x78ee4d};
        const uint32_t RESPONSE_OPERAND = 4;
        const uint32_t RESPONSE_ORIGIN = 32;
        struct Immediate{const char* name; uint32_t address; uint32_t offset; int size; bool sign;};
        const Immediate IMMEDIATES[] = {
            {"gear_max", 0x78e782, 3, 1, true}, {"gear_min", 0x78e78f, 3, 1, true},
            {"depth_step", 0x78e83f, 2, 4, true}, {"depth_limit", 0x78e875, 3, 4, true},
            {"pitch_step", 0x78e8d9, 2, 1, true}, {"yaw_step", 0x78e90d, 2, 1, true},
            {"pitch_limit", 0x78e92d, 3, 4, true}, {"yaw_limit", 0x78e94d, 3, 4, true},
            {"yaw_wrap", 0x78e959, 2, 4, true}, {"control_limit", 0x78eda7, 3, 1, true},
            {"pitch_recovery", 0x78f4ca, 2, 2, true}, {"world_limit", 0x78f476, 3, 4, true},
            {"floor_shift", 0x7957c1, 2, 1, false}, {"speed_shift", 0x79008e, 2, 1, false},
            {"mine_damage", 0x78f7b6, 3, 4, true}, {"hit_damage", 0x79343f, 2, 4, true},
            // The builder of the vertices of the terrain (0x798d01): the height of a floor of digit 0 (in 12 bit
            // fixed point), the blue and green of the colour of a floor, and the offset to the centre of a cell,
            // and the drawer of the terrain (0x796340): how many cells it draws before the ship and in all.
            {"terrain_top", 0x798da0, 2, 4, false}, {"terrain_blue_step", 0x798df7, 2, 1, false},
            {"terrain_blue_base", 0x798dfa, 1, 4, false}, {"terrain_green_shift", 0x798e1c, 2, 1, false},
            {"terrain_green_base", 0x798e1f, 1, 4, false}, {"terrain_centre", 0x798d5f, 2, 1, false},
            {"terrain_window_back", 0x7963d6, 2, 1, false}, {"terrain_window", 0x796407, 2, 1, false},
            // The trail of a torpedo (0x79365d): the shift that makes the vector of its roll the width.
            {"trail_shift", 0x793971, 2, 1, false},
            // The marks of the contacts of the sonar (0x784b7e): the colour of each state of the sonar, and the size of
            // the square, that is its base plus an add minus the distance over a divisor, taken between a least and a
            // greatest number (and a number for the ones that are further away).
            {"contact_red", 0x784bef, 3, 4, false}, {"contact_yellow", 0x784bf8, 3, 4, false},
            {"contact_dark", 0x784c01, 3, 4, false}, {"contact_green", 0x784c0a, 3, 4, false},
            {"contact_white", 0x784c11, 3, 4, false}, {"contact_least", 0x784dae, 6, 1, false},
            {"contact_greatest", 0x784dc1, 6, 1, false}, {"contact_far", 0x784dca, 6, 4, false},
            {"contact_base", 0x784dd4, 1, 4, false}, {"contact_add", 0x784ddf, 2, 1, false},
            // The line under a contact (0x7851b0): the depth that it goes down to.
            {"contact_pole", 0x785225, 3, 4, false},
            /**
             * The column under a mine (0x790f6d to 0x792146): a square with the width of the cell, from the depth of the
             * mine rounded up to a cell (plus this many units, 0x790f90) down to the bottom (a float, 0x79108b), with
             * the colour of the mine (0x7917f3) that is transparent at the bottom. The alpha of the mines goes down by
             * this many bits of a counter a frame from the start value (0x7917e6 and 0x7917e9), and comes back up when
             * it passes zero.
             */
            {"mine_column_top", 0x790f90, 2, 1, false},
            {"mine_column_bottom", 0x79108b, 6, 4, false},
            {"mine_colour", 0x7917f3, 2, 4, false},
            {"mine_fade_shift", 0x7917e6, 2, 1, false},
            {"mine_fade_start", 0x7917e9, 1, 4, false},
            /** The alpha of the mines in the view of the map (0x7908ff), where they have no column (0x791854). */
            {"mine_map_alpha", 0x7908ff, 3, 1, false},
            /**
             * The sounds. The game plays one-shot sounds in the channels 1 (the sonar, 0x77441b) and 4 (a torpedo that
             * leaves, 0x7956ee, one that hits, 0x793401, and a mine that blows up, 0x793341), and two sounds that loop in
             * the channels 2 and 3 (the enemies that the sonar shows, 0x7755e8, and the shots, 0x775605), whose volume and
             * side follow how near they are (0x7890df and 0x788e96, that do not count what is further than 0x140, the
             * constant of 0x788ef0 and 0x789137). The channels start with a volume (0x775576 and 0x775593), and the
             * sounds are in the middle (0x774420). The music is the track 70 in the story (0x773b97) and 88 in the
             * arcade (0x773bb3), and the music fades in 300 frames (0x774ba9) when the mission ends.
             */
            {"sound_sonar", 0x77441b, 1, 4, false},
            {"sound_launch", 0x7956ee, 1, 4, false},
            {"sound_hit", 0x793401, 1, 4, false},
            {"sound_mine", 0x793341, 1, 4, false},
            {"sound_enemies", 0x7755e8, 1, 4, false},
            {"sound_shots", 0x775605, 1, 4, false},
            {"sound_near_shot", 0x788ef0, 1, 4, false},
            {"sound_near_enemy", 0x789137, 1, 4, false},
            {"sound_volume_effects", 0x775576, 1, 1, false},
            {"sound_volume_loops", 0x775593, 1, 1, false},
            {"sound_pan_centre", 0x774420, 1, 1, false},
            {"music_story", 0x773b97, 1, 1, false},
            {"music_arcade", 0x773bb3, 1, 1, false},
            {"music_fade", 0x774ba9, 1, 4, false},
            /**
             * The alarm (0x788b61 to 0x788e83): a sound that loops (the number of 0x788e37, with the side of 0x788e35)
             * whose volume is the sum of what each warning light adds (0x788c1f, 0x788cbe, 0x788d60 and 0x788e02, for
             * the lights of the corner, the unused one, and the two of the middle), up to 0x788e22. In the story, the
             * music changes with the time (0x7748c4 to 0x774935): at a second it fades to a volume in some time, and
             * at the next it is another track, whose volume follows the one of the alarm after that.
             */
            {"alarm_sound", 0x788e37, 1, 4, false},
            {"alarm_pan", 0x788e35, 1, 1, false},
            {"alarm_add_corner", 0x788c1f, 1, 1, false},
            {"alarm_add_unused", 0x788cbe, 2, 1, false},
            {"alarm_add_first", 0x788d60, 2, 1, false},
            {"alarm_add_second", 0x788e02, 1, 1, false},
            {"alarm_max", 0x788e22, 3, 1, false},
            {"story_fade_second", 0x7748c4, 6, 1, false},
            {"story_fade_volume", 0x7748d9, 1, 1, false},
            {"story_fade_time", 0x7748db, 1, 1, false},
            {"story_music_second", 0x7748ea, 6, 1, false},
            {"story_music", 0x774901, 1, 1, false},
            {"story_follow_time", 0x774935, 1, 1, false},
            /**
             * The camera. A change of view takes this much of 0x1000 each frame (0x78f16a); the start of a stage comes
             * from a pitch lower by this much (0x78ff41), a distance (0x78ffd7) and a projection distance (0x790009),
             * in this much each frame (0x790045), and the end of the mission goes to a pitch (0x775633), a distance
             * (0x7756b3) and a projection distance (0x7756df), in this much each frame (0x775705). The lag of the
             * camera (0x78e997 to 0x78ebf6): how far it can be from the ship before the arrows move it (pitch,
             * 0x78ead7, and yaw, 0x78eb84), the limit of what the arrows ask (0x78ea47) and the steps of that, and the
             * steps to go back (0x78eb14, 0x78ebc1) and where the difference of the yaw wraps (0x78eb4c).
             */
            {"view_step", 0x78f16a, 6, 4, false}, {"intro_pitch", 0x78ff41, 2, 4, false},
            {"intro_start", 0x78ffd7, 3, 4, false}, {"intro_lens_start", 0x790009, 3, 4, false},
            {"intro_step", 0x790045, 6, 4, false}, {"end_pitch", 0x775633, 3, 4, true},
            {"end_distance", 0x7756b3, 3, 4, false}, {"end_lens", 0x7756df, 3, 4, false},
            {"end_step", 0x775705, 6, 4, false}, {"lag_pitch_limit", 0x78ead7, 3, 4, true},
            {"lag_yaw_limit", 0x78eb84, 3, 4, true}, {"lag_target_limit", 0x78ea47, 3, 4, false},
            {"lag_pitch_step", 0x78e9de, 2, 1, false}, {"lag_yaw_step", 0x78ea20, 2, 1, false},
            {"lag_pitch_return", 0x78eb14, 3, 1, false}, {"lag_yaw_return", 0x78ebc1, 2, 2, false},
            {"lag_yaw_wrap", 0x78eb4c, 3, 4, false},
            /**
             * The shake of the screen (0x78935e): what the phases turn each frame (0x776f09 and 0x776f1b), what the
             * amplitude goes down each frame (0x776eff) and, when the ship is destroyed, in the end (0x774b5d), the
             * number of steps that a mine adds (0x78f7c2) and the shift that scales the offset down (0x78940e).
             */
            {"shake_step_x", 0x776f09, 7, 2, false}, {"shake_step_y", 0x776f1b, 7, 2, false},
            {"shake_decay", 0x776eff, 6, 4, true}, {"shake_end_decay", 0x774b5d, 6, 4, true},
            {"shake_mine", 0x78f7c2, 2, 1, false}, {"shake_shift", 0x78940e, 2, 1, false}
        };
        /** The ship that is destroyed adds twice the step of a shot: the scale of the index of 0x774b54 (a lea). */
        const uint32_t SHAKE_END_SCALE = 0x774b56;
        /**
         * The colours of the trails of the torpedoes: twenty values, five sets of four, that the setup of the game
         * (0x782a33) stores with moves of 10 bytes, with the colour in the last four of them.
         */
        const uint32_t TRAIL_COLOURS = 0x782a33;
        const uint32_t TRAIL_COLOUR_COUNT = 20;
        /**
         * The record that sets the ship up (the function at 0x78fd76 reads it; the setup of the minigame passes it
         * from 0x773bd2): position in cells (x, depth, z), health, pitch, yaw, roll (shorts), the factor that
         * scales the speeds, the number of the camera and the model. Names and offsets.
         */
        const uint32_t START_INSTRUCTION = 0x773bd2;
        const uint32_t START_OPERAND = 1;
        struct StartField{const char* name; uint32_t offset; int size;};
        const StartField START_FIELDS[] = {
            {"start_x", 0x00, 4}, {"start_depth", 0x04, 4}, {"start_z", 0x08, 4}, {"health", 0x10, 4},
            {"start_pitch", 0x14, 2}, {"start_yaw", 0x16, 2}, {"start_roll", 0x18, 2}, {"speed_factor", 0x1c, 4},
            {"camera", 0x20, 4}, {"model", 0x24, 4}
        };
        /** The surface: the operand of the move that reads the depth limit above the water (2 bytes after). */
        const uint32_t SURFACE_INSTRUCTION = 0x78f464;
        const uint32_t SURFACE_OPERAND = 2;
        /** The number that is added to the digit of a cell to get its floor (0x795770, the move that reads it). */
        const uint32_t OFFSET_INSTRUCTION = 0x795776;
        const uint32_t OFFSET_OPERAND = 1;
        /** The time of a mission, in sixtieths of a second: the move that reads it (0x773c60) into the clock. */
        const uint32_t TIME_INSTRUCTION = 0x773c60;
        const uint32_t TIME_OPERAND = 2;
        /** The maps are followed by the parameters of the stage and the table of points, with these distances. */
        /**
         * The sonar and the launchers. The code that loads the numbers of a camera (0x78f19d) reads the first number
         * of an entry of the table of the cameras (0x38 bytes each): the place of the launchers (to the side and up),
         * the range and the window of the sonar, and what its pulse grows each frame. The recharge of a launcher
         * (0x78faae) and the top speeds of a torpedo (0x795279) and of a shot of the enemies (0x7952a8) are numbers
         * that those moves read.
         */
        const uint32_t CAMERAS_INSTRUCTION = 0x78f19d;
        const uint32_t CAMERAS_OPERAND = 2;
        const uint32_t CAMERA_SIZE = 0x38;
        /** The numbers of the sonar start this far into the record of a view. */
        const uint32_t CAMERA_FIELDS_START = 0x20;
        struct CameraField{const char* name; uint32_t offset;};
        const CameraField CAMERA_FIELDS[] = {
            {"launcher_side", 0x00}, {"launcher_up", 0x04}, {"sonar_range", 0x08}, {"sonar_window", 0x0c},
            {"sonar_speed", 0x10}
        };
        struct Number{const char* name; uint32_t instruction;};
        const Number NUMBERS[] = {{"launcher_recharge", 0x78faae}, {"torpedo_speed", 0x795279}, {"shot_speed", 0x7952a8},
            {"mine_count", 0x773c18}, {"shake", 0x793427}, {"trail_interval", 0x793241},
            {"cone_front", 0x783c8e}, {"cone_aim", 0x783d06}};
        const uint32_t NUMBER_OPERAND = 2;

        const uint32_t PARAMETERS_AFTER_MAP = 0x1008;
        const uint32_t POINTS_AFTER_MAP = 0x1808;
        const uint32_t MAX_TRIANGLES = 64;

        const ExeImage::Section* Find(const ExeImage& exe, const uint32_t address, const uint32_t size){
            for (const ExeImage::Section& section : exe.GetSections()){
                if (address < section.address) continue;
                if (address - section.address + static_cast<size_t>(size) <= section.data.size()) return &section;
            }
            return nullptr;
        }

        uint8_t ReadByte(const ExeImage& exe, const uint32_t address){
            const ExeImage::Section* section = Find(exe, address, 1);
            if (section == nullptr) throw std::runtime_error("ff7.exe doesn't have the tables of the submarine minigame");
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

        /** Reads a map: the rows of digits that end in a zero byte. */
        std::vector<std::string> ReadMap(const ExeImage& exe, const uint32_t address){
            std::vector<std::string> rows;
            for (size_t row = 0; row < MAP_SIDE; ++ row){
                std::string text;
                for (size_t column = 0; column < MAP_SIDE; ++ column){
                    const uint8_t cell = ReadByte(exe, address + static_cast<uint32_t>(row * MAP_SIDE + column));
                    if (cell < '0' || cell > '8') throw std::runtime_error("ff7.exe doesn't have the maps of the submarine minigame");
                    text += static_cast<char>(cell);
                }
                rows.push_back(text);
            }
            if (ReadByte(exe, address + static_cast<uint32_t>(MAP_SIDE * MAP_SIDE)) != 0)
                throw std::runtime_error("ff7.exe doesn't have the maps of the submarine minigame");
            return rows;
        }

        Entry ReadEntry(const ExeImage& exe, const uint32_t address){
            Entry entry{};
            for (size_t i = 0; i < ENTRY_NUMBERS; ++ i) entry[i] = static_cast<int32_t>(ReadDword(exe, address + 4 * i));
            return entry;
        }

        bool AllZero(const Entry& entry){
            for (const int32_t value : entry) if (value != 0) return false;
            return true;
        }

        /** Reads the records of the models that make sense: with a few triangles that point to points that exist. */
        std::vector<Model> ReadModels(const ExeImage& exe){
            const uint32_t table = ReadDword(exe, MODELS_INSTRUCTION + MODELS_OPERAND);
            std::vector<Model> models;
            for (uint32_t number = 0; number < MAX_MODELS; ++ number){
                const uint32_t record = table + 16 * number;
                const uint32_t vertices = ReadDword(exe, record);
                const uint32_t triangles = ReadDword(exe, record + 4);
                const uint32_t colours = ReadDword(exe, record + 8);
                const uint32_t count = ReadDword(exe, record + 12);
                if (count < 2 || count > MAX_MODEL_TRIANGLES || triangles <= vertices || Find(exe, colours, 12 * (count - 1)) == nullptr) break;
                const uint32_t vertex_count = (triangles - vertices) / 8;
                Model model;
                for (uint32_t i = 0; i < vertex_count; ++ i)
                    model.vertices.push_back({ReadShort(exe, vertices + 8 * i), ReadShort(exe, vertices + 8 * i + 2), ReadShort(exe, vertices + 8 * i + 4)});
                for (uint32_t i = 0; i + 1 < count; ++ i){
                    std::array<int, 3> triangle{};
                    for (uint32_t j = 0; j < 3; ++ j){
                        triangle[j] = ReadByte(exe, triangles + 4 * i + j);
                        if (static_cast<uint32_t>(triangle[j]) >= vertex_count)
                            throw std::runtime_error("ff7.exe doesn't have the models of the submarine minigame");
                    }
                    model.triangles.push_back(triangle);
                    std::array<std::array<int, 3>, 3> corners{};
                    for (uint32_t corner = 0; corner < 3; ++ corner)
                        for (uint32_t j = 0; j < 3; ++ j) corners[corner][j] = ReadByte(exe, colours + 12 * i + 4 * corner + j);
                    model.colours.push_back(corners);
                }
                models.push_back(model);
            }
            if (models.empty()) throw std::runtime_error("ff7.exe doesn't have the models of the submarine minigame");
            return models;
        }

        int ReadSigned(const ExeImage& exe, const uint32_t address, const int size, const bool sign){
            uint32_t value = 0;
            for (int i = 0; i < size; ++ i) value |= static_cast<uint32_t>(ReadByte(exe, address + i)) << (8 * i);
            if (!sign || size >= 4) return static_cast<int>(value);
            const uint32_t top = 1u << (8 * size - 1);
            return (value & top) != 0 ? static_cast<int>(value) - static_cast<int>(top << 1) : static_cast<int>(value);
        }

        Ship ReadShip(const ExeImage& exe){
            Ship ship;
            const uint32_t speeds = ReadDword(exe, SPEEDS_INSTRUCTION + SPEEDS_OPERAND);
            for (size_t i = 0; i < SPEEDS; ++ i) ship.speeds.push_back(static_cast<int32_t>(ReadDword(exe, speeds + 4 * static_cast<uint32_t>(i))));
            for (size_t table = 0; table < 4; ++ table){
                const uint32_t start = ReadDword(exe, RESPONSE_INSTRUCTIONS[table] + RESPONSE_OPERAND) - RESPONSE_ORIGIN;
                for (size_t i = 0; i < RESPONSES; ++ i) ship.responses[table].push_back(ReadShort(exe, start + 2 * static_cast<uint32_t>(i)));
            }
            for (const Immediate& immediate : IMMEDIATES)
                ship.constants.emplace_back(immediate.name, ReadSigned(exe, immediate.address + immediate.offset, immediate.size, immediate.sign));
            // The distance that makes a step of the size of the square is a float in the constants of the code.
            const uint32_t divisor_bits = ReadDword(exe, ReadDword(exe, 0x784d9d + 2));
            float divisor = 0;
            std::memcpy(&divisor, &divisor_bits, 4);
            ship.constants.emplace_back("contact_divisor", static_cast<int>(divisor));
            for (uint32_t i = 0; i < TRAIL_COLOUR_COUNT; ++ i)
                ship.constants.emplace_back("trail_colour_" + std::to_string(i), ReadSigned(exe, TRAIL_COLOURS + 10 * i + 6, 4, false));
            const uint32_t start = ReadDword(exe, START_INSTRUCTION + START_OPERAND);
            for (const StartField& field : START_FIELDS)
                ship.constants.emplace_back(field.name, ReadSigned(exe, start + field.offset, field.size, true));
            const uint32_t surface = ReadDword(exe, SURFACE_INSTRUCTION + SURFACE_OPERAND);
            const uint32_t offset = ReadDword(exe, OFFSET_INSTRUCTION + OFFSET_OPERAND);
            ship.constants.emplace_back("floor_offset", static_cast<int32_t>(ReadDword(exe, offset)));
            ship.constants.emplace_back("surface", static_cast<int32_t>(ReadDword(exe, surface)));
            ship.constants.emplace_back("time_limit", static_cast<int32_t>(ReadDword(exe, ReadDword(exe, TIME_INSTRUCTION + TIME_OPERAND))));
            // The numbers of the camera that the ship starts with.
            uint32_t camera = 0;
            for (const auto& constant : ship.constants) if (constant.first == "camera") camera = static_cast<uint32_t>(constant.second);
            if (camera > 3) throw std::runtime_error("ff7.exe doesn't have the camera of the submarine minigame");
            const uint32_t cameras = ReadDword(exe, CAMERAS_INSTRUCTION + CAMERAS_OPERAND);
            for (const CameraField& field : CAMERA_FIELDS)
                ship.constants.emplace_back(field.name, static_cast<int32_t>(ReadDword(exe, cameras + CAMERA_SIZE * camera + field.offset)));
            // The five views of the camera: the angles, the distance, the projection distance and two flags.
            struct ViewField{const char* name; uint32_t offset;};
            const ViewField VIEW_FIELDS[] = {{"pitch", 0x00}, {"yaw", 0x04}, {"roll", 0x08}, {"distance", 0x10}, {"lens", 0x14},
              {"tilts", 0x18}, {"lags", 0x1c}};
            const uint32_t views = cameras - CAMERA_FIELDS_START;
            for (uint32_t view = 0; view < 5; ++ view)
                for (const ViewField& field : VIEW_FIELDS)
                    ship.constants.emplace_back("view" + std::to_string(view) + "_" + field.name,
                      static_cast<int32_t>(ReadDword(exe, views + CAMERA_SIZE * view + field.offset)));
            ship.constants.emplace_back("shake_end", 1 << (ReadByte(exe, SHAKE_END_SCALE) >> 6));
            for (const Number& number : NUMBERS)
                ship.constants.emplace_back(number.name, static_cast<int32_t>(ReadDword(exe, ReadDword(exe, number.instruction + NUMBER_OPERAND))));
            return ship;
        }

        Mesh ReadMesh(const ExeImage& exe){
            const uint32_t vertices = ReadDword(exe, MESH_VERTICES + MESH_OPERAND);
            const uint32_t triangles = ReadDword(exe, MESH_TRIANGLES + MESH_OPERAND);
            const uint32_t extra = ReadDword(exe, MESH_EXTRA + MESH_OPERAND);
            const uint32_t count = ReadByte(exe, MESH_COUNT + MESH_COUNT_OPERAND);
            if (count == 0 || count > MAX_TRIANGLES) throw std::runtime_error("ff7.exe doesn't have the mine of the submarine minigame");
            Mesh mesh;
            int highest = -1;
            for (uint32_t i = 0; i < count; ++ i){
                std::array<int, 3> triangle{};
                for (uint32_t j = 0; j < 3; ++ j){
                    triangle[j] = ReadByte(exe, triangles + 4 * i + j);
                    if (triangle[j] > highest) highest = triangle[j];
                }
                mesh.triangles.push_back(triangle);
                std::array<int, 4> colour{};
                for (uint32_t j = 0; j < 4; ++ j) colour[j] = ReadByte(exe, extra + 4 * i + j);
                mesh.extra.push_back(colour);
            }
            // A vertex is three numbers of 16 bits and one of padding.
            for (int i = 0; i <= highest; ++ i){
                const uint32_t address = vertices + 8 * static_cast<uint32_t>(i);
                mesh.vertices.push_back({ReadShort(exe, address), ReadShort(exe, address + 2), ReadShort(exe, address + 4)});
            }
            return mesh;
        }

        template<typename Rows> void WriteRows(std::ostream& out, const char* name, const Rows& rows, const char* indent){
            out << indent << name << " = {\n";
            for (const std::string& row : rows) out << indent << "    \"" << row << "\",\n";
            out << indent << "},\n";
        }

        void WriteEntry(std::ostream& out, const Entry& entry){
            out << "{";
            for (size_t i = 0; i < entry.size(); ++ i) out << (i > 0 ? ", " : "") << entry[i];
            out << "}";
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

    Tables Read(const ExeImage& exe){
        if (!IsKnownVersion(exe))
            throw std::runtime_error("The code of the submarine minigame in ff7.exe is not of a known version");
        return ReadTables(exe);
    }

    Tables ReadTables(const ExeImage& exe){
        Tables tables;
        for (size_t stage_number = 0; stage_number < STAGES; ++ stage_number){
            Stage stage;
            const uint32_t second_start = ReadDword(exe, SETUP_TABLE + 4 * static_cast<uint32_t>(stage_number));
            const uint32_t map_b = ReadDword(exe, second_start + SETUP_MAP_OPERAND);
            const uint32_t points_start = ReadDword(exe, POINTS_TABLE + 4 * static_cast<uint32_t>(stage_number));
            const uint32_t points = ReadDword(exe, points_start + POINTS_OPERAND);
            // The tables of a stage follow its second map.
            if (points != map_b + POINTS_AFTER_MAP)
                throw std::runtime_error("ff7.exe doesn't have the tables of the stages of the submarine minigame");
            stage.map_b = ReadMap(exe, map_b);
            stage.map_a = ReadMap(exe, ReadDword(exe, FIRST_MAPS[stage_number] + FIRST_MAP_OPERAND));
            for (size_t i = 0; i < POINTS; ++ i) stage.points.push_back(ReadEntry(exe, points + 32 * static_cast<uint32_t>(i)));
            while (!stage.points.empty() && AllZero(stage.points.back())) stage.points.pop_back();
            const uint32_t parameters = map_b + PARAMETERS_AFTER_MAP;
            for (size_t i = 0; i < PARAMETER_NUMBERS; ++ i)
                stage.parameters[i] = static_cast<int32_t>(ReadDword(exe, parameters + 4 * static_cast<uint32_t>(i)));
            tables.stages.push_back(stage);
        }
        const uint32_t types = ReadDword(exe, TYPES_INSTRUCTION + TYPES_OPERAND);
        for (size_t i = 0; i < TYPES; ++ i) tables.types.push_back(ReadEntry(exe, types + 32 * static_cast<uint32_t>(i)));
        tables.mine = ReadMesh(exe);
        tables.models = ReadModels(exe);
        tables.ship = ReadShip(exe);
        return tables;
    }

    std::string ToLua(const Tables& tables){
        std::ostringstream out;
        out << "-- The tables of the submarine minigame, from ff7.exe. Stages, points and types are numbered from 0.\n"
          "-- The maps are lists of rows of digits, 0 to 8. A point is: x, y, z (cells), 0, 128, speed, next point, 0.\n"
          "-- The meaning of the types and the parameters is not known yet.\n"
          "-- The models have points, triangles (indices of the points, from 0) and three colours (r, g, b) for each triangle.\n"
          "SubmarineData = {\n    stages = {\n";
        for (const Stage& stage : tables.stages){
            out << "        {\n";
            WriteRows(out, "map_a", stage.map_a, "            ");
            WriteRows(out, "map_b", stage.map_b, "            ");
            out << "            points = {\n";
            for (const Entry& point : stage.points){
                out << "                ";
                WriteEntry(out, point);
                out << ",\n";
            }
            out << "            },\n            parameters = {";
            for (size_t i = 0; i < stage.parameters.size(); ++ i)
                out << (i % 16 == 0 ? "\n                " : " ") << stage.parameters[i] << ",";
            out << "\n            },\n        },\n";
        }
        out << "    },\n    types = {\n";
        for (const Entry& type : tables.types){
            out << "        ";
            WriteEntry(out, type);
            out << ",\n";
        }
        out << "    },\n    mine = {\n        vertices = {";
        for (const auto& vertex : tables.mine.vertices) out << " {" << vertex[0] << ", " << vertex[1] << ", " << vertex[2] << "},";
        out << " },\n        triangles = {";
        for (const auto& triangle : tables.mine.triangles) out << " {" << triangle[0] << ", " << triangle[1] << ", " << triangle[2] << "},";
        out << " },\n        extra = {";
        for (const auto& colour : tables.mine.extra)
            out << " {" << colour[0] << ", " << colour[1] << ", " << colour[2] << ", " << colour[3] << "},";
        out << " },\n    },\n    models = {\n";
        for (const Model& model : tables.models){
            out << "        {\n            vertices = {";
            for (const auto& vertex : model.vertices) out << " {" << vertex[0] << ", " << vertex[1] << ", " << vertex[2] << "},";
            out << " },\n            triangles = {";
            for (const auto& triangle : model.triangles) out << " {" << triangle[0] << ", " << triangle[1] << ", " << triangle[2] << "},";
            out << " },\n            colours = {";
            for (const auto& corners : model.colours){
                out << " {";
                for (const auto& colour : corners) out << "{" << colour[0] << ", " << colour[1] << ", " << colour[2] << "},";
                out << "},";
            }
            out << " },\n        },\n";
        }
        out << "    },\n    ship = {\n        speeds = {";
        for (const int speed : tables.ship.speeds) out << " " << speed << ",";
        out << " },\n        responses = {\n";
        for (const auto& table : tables.ship.responses){
            out << "            {";
            for (const int value : table) out << " " << value << ",";
            out << " },\n";
        }
        out << "        },\n        constants = {\n";
        for (const auto& constant : tables.ship.constants) out << "            " << constant.first << " = " << constant.second << ",\n";
        out << "        },\n    },\n}\n";
        return out.str();
    }
}
