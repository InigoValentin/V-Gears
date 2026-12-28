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
#include <cctype>
#include <cstring>
#include <stdexcept>
#include "installer/formats/HighwayExe.h"

namespace HighwayExe{

    namespace{

        /** The code of the chase, and the FNV-1a hash it has in the version the addresses are for. */
        const uint32_t CODE_START = 0x64ff90;
        const uint32_t CODE_END = 0x660000;
        const uint32_t CODE_HASH = 0xa572c481;
        /** The table of models: for each one, its HRC file, two numbers, ten A files and two numbers. */
        const uint32_t MODEL_TABLE = 0x900264;
        const uint32_t MODEL_SIZE = 15 * 4;
        const int MODEL_ANIMATIONS = 10;
        const uint32_t ANIMATIONS_OFFSET = 3 * 4;
        const size_t MAX_MODELS = 32;
        /** Lists of pointers to file names, which end with a null one. */
        const uint32_t PIECE_TABLE = 0x8ff708;
        const uint32_t ASPHALT_TABLE = 0x8ff548;
        const uint32_t BARRIER_TABLE = 0x8ff578;
        const size_t MAX_FILES = 256;
        /** The numbers of the background pieces: skyline, clouds, pillars and sky. */
        const uint32_t BACKGROUND[] = {0x65911a, 0x659140, 0x659166, 0x65918c};
        /** The scales that the scenery and the background are loaded with, floating point numbers. */
        const uint32_t BACKGROUND_SCALE = 0x659c2d;
        const uint32_t PIECE_SCALE = 0x659c36;
        const uint32_t BACKGROUND_DROP = 0x7ad8e8;

        /** The scale that every model with a skeleton is given once loaded (call 0x652b21). */
        const uint32_t MODEL_SCALE = 0x652b1d;
        /** The field of view of the camera, up and down, in degrees (call 0x65a001). */
        const uint32_t CAMERA_FOV = 0x659ffd;
        const size_t MAX_NAME = 16;

        const ExeImage::Section* Find(const ExeImage& exe, const uint32_t address, const uint32_t size){
            for (const ExeImage::Section& section : exe.GetSections()){
                if (address < section.address) continue;
                if (address - section.address + static_cast<size_t>(size) <= section.data.size()) return &section;
            }
            return nullptr;
        }

        int ReadOperand(const ExeImage& exe, const Operand& operand){
            const ExeImage::Section* section = Find(exe, operand.address, operand.size);
            if (section == nullptr)
                throw std::runtime_error(std::string("ff7.exe doesn't have the number ") + operand.name);
            uint32_t value = 0;
            for (int i = 0; i < operand.size; ++ i)
                value |= static_cast<uint32_t>(section->data[operand.address - section->address + i]) << (8 * i);
            const int bits = operand.size * 8;
            if (operand.is_signed && bits < 32 && (value >> (bits - 1)) != 0) value |= ~0u << bits;
            return static_cast<int>(value);
        }

        /** A file name, in lower case and without extension, or empty if there is none at the address. */
        std::string ReadName(const ExeImage& exe, const uint32_t address){
            std::string name;
            for (uint32_t i = 0; i < MAX_NAME; ++ i){
                const ExeImage::Section* section = Find(exe, address + i, 1);
                if (section == nullptr) return "";
                const char c = static_cast<char>(section->data[address + i - section->address]);
                if (c == '\0') return name.substr(0, name.find('.'));
                if (!std::isalnum(static_cast<unsigned char>(c)) && c != '.' && c != '_') return "";
                name += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
            return "";
        }

        std::vector<std::string> ReadNames(const ExeImage& exe, const uint32_t table){
            std::vector<std::string> names;
            while (names.size() < MAX_FILES){
                const uint32_t pointer = exe.ReadDword(table + static_cast<uint32_t>(names.size()) * 4);
                if (pointer == 0) break;
                const std::string name = ReadName(exe, pointer);
                if (name.empty()) break;
                names.push_back(name);
            }
            if (names.empty()) throw std::runtime_error("ff7.exe doesn't have the files of the road");
            return names;
        }

        float ReadFloat(const ExeImage& exe, const uint32_t address){
            const uint32_t value = static_cast<uint32_t>(ReadOperand(exe, {"scale", address, 4, true}));
            float result = 0;
            std::memcpy(&result, &value, sizeof(result));
            return result;
        }
    }

    const char* const TIMELINE_DELAY = "timeline_delay";

    const std::vector<Operand>& Operands(){
        // Each one is checked in the code that its address belongs to, see doc/TODO.md.
        static const std::vector<Operand> operands = {
          {"road_speed", 0x65005b, 4, true},
          {"timeline_delay", 0x650c5a, 1, true},
          {"health_full", 0x6500e7, 2, false},
          {"first_spawn_frame", 0x652837, 1, true},
          {"spawn_chance", 0x653650, 4, true},
          {"spawn_x_left", 0x653365, 4, true},
          {"spawn_x_middle", 0x65337b, 4, true},
          {"spawn_x_right", 0x653391, 4, true},
          {"spawn_z", 0x65336f, 4, true},
          {"enemy_health_0", 0x65374e, 4, true},
          {"enemy_health_1", 0x653787, 4, true},
          {"enemy_health_2", 0x6537bd, 4, true},
          {"player_start_z", 0x652bd9, 4, true},
          {"player_max_z", 0x652be3, 4, true},
          {"player_min_z", 0x652bed, 4, true},
          {"player_first", 0x652c0e, 4, true},
          {"player_second", 0x652c18, 4, true},
          {"player_first_radius", 0x652c22, 4, true},
          {"player_second_radius", 0x652c2c, 4, true},
          {"tilt_step", 0x652c36, 4, true},
          {"tilt_return", 0x652c43, 4, true},
          {"truck_start_z", 0x652e5f, 4, true},
          {"truck_max_z", 0x652e69, 4, true},
          {"truck_min_z", 0x652e73, 4, true},
          {"truck_burst_chance", 0x652e8a, 4, true},
          {"truck_push", 0x652e94, 4, true},
          {"truck_first", 0x652e9e, 4, true},
          {"truck_second", 0x652ea8, 4, true},
          {"truck_first_radius", 0x652eb2, 4, true},
          {"truck_second_radius", 0x652ebc, 4, true},
          {"truck_burst_frames", 0x653f78, 4, true},
          {"enemy_max_z", 0x65325d, 4, true},
          {"enemy_min_z", 0x653267, 4, true},
          {"enemy_first", 0x65327e, 4, true},
          {"enemy_second", 0x653288, 4, true},
          {"enemy_first_radius", 0x653292, 4, true},
          {"enemy_second_radius", 0x65329c, 4, true},
          {"ball_start_x", 0x653074, 4, true},
          {"ball_start_z", 0x65307e, 4, true},
          {"ball_max_z", 0x653088, 4, true},
          {"ball_min_z", 0x653092, 4, true},
          {"ball_first", 0x6530a9, 4, true},
          {"ball_second", 0x6530b3, 4, true},
          {"ball_first_radius", 0x6530bd, 4, true},
          {"ball_second_radius", 0x6530c7, 4, true},
          {"ball_chance", 0x6530d1, 4, true},
          {"ball_push", 0x6530e8, 4, true},
          {"ball_frames", 0x6530f5, 4, true},
          {"ball_margin", 0x6534e2, 4, true},
          {"road_margin", 0x6534d1, 1, true},
          {"tilt_max", 0x653628, 4, true},
          {"player_push", 0x653b5e, 4, true},
          {"friction_shift", 0x653bad, 1, true},
          {"friction_divisor", 0x653bb0, 4, true},
          {"lean_dead", 0x653c18, 4, true},
          {"lean_return", 0x653c29, 4, true},
          {"lean_max", 0x653cb5, 4, true},
          {"lean_widening_shift", 0x653cef, 1, true},
          {"swing_frames", 0x653a28, 4, true},
          {"right_hit_before", 0x6547ca, 1, true},
          {"right_hit_after", 0x6547d6, 1, true},
          {"left_hit_after", 0x6547e6, 1, true},
          {"left_hit_before", 0x6547f2, 1, true},
          {"sword_reach", 0x6548aa, 4, true},
          {"right_angle_below", 0x6548ff, 4, true},
          {"right_angle_above", 0x65490c, 4, true},
          {"left_angle_above", 0x65492e, 4, true},
          {"left_angle_below", 0x654937, 4, true},
          {"sword_damage", 0x6549b5, 1, true},
          {"tilt_dead", 0x654b27, 1, true},
          {"tilt_shift", 0x654b36, 1, true},
          {"lean_shift", 0x654b42, 1, true},
          {"lean_center", 0x654b46, 1, true},
          {"lean_first_frame", 0x653592, 4, true},
          {"lean_last_frame", 0x65359c, 4, true},
          {"bump_speed", 0x655ed2, 4, true},
          {"falling_damage", 0x65605c, 1, true},
          {"damage_cloud", 0x65609e, 1, true},
          {"bump_damage", 0x6560c6, 1, true},
          {"ball_damage", 0x6560de, 1, true},
          {"score_enemy", 0x656191, 4, true},
          {"dying_frames", 0x6561d4, 4, true},
          {"hit_frames", 0x65626e, 4, true},
          {"score_truck_hit", 0x65629b, 1, true},
          {"damage_truck", 0x6562d1, 4, true},
          {"corner_0", 0x6562d6, 1, true},
          {"corner_1", 0x6562f7, 1, true},
          {"corner_2", 0x656318, 1, true},
          {"corner_3", 0x656339, 1, true},
          {"fall_acceleration", 0x655088, 4, true},
          {"leaving_speed", 0x656381, 4, true},
          {"leaving_z", 0x656456, 4, true},
          {"enemy_speed_0", 0x65654d, 4, true},
          {"flee_distance", 0x656586, 4, true},
          {"flee_speed", 0x656598, 4, true},
          {"return_speed", 0x6565be, 4, true},
          {"enemy_speed_1", 0x656695, 4, true},
          {"enemy_speed_2", 0x6567b5, 4, true},
          {"swerve_chance", 0x65681a, 4, true},
          {"swerve_frames", 0x65682b, 4, true},
          {"swerve_angle", 0x656859, 4, true},
          {"road_edge", 0x656b74, 1, true},
          {"barrier_height", 0x656ba4, 2, true},
          {"rider_ahead", 0x650b9f, 4, true},
          {"segment_length", 0x65719d, 2, true},
          {"road_drawn", 0x6577c2, 1, true},
          {"road_end_tile", 0x657498, 1, true},
          // The camera and the endings.
          {"eye_height", 0x65ac69, 2, true},
          {"target_height", 0x65ac92, 2, true},
          {"lateral_times", 0x65ac52, 1, true},
          {"lateral_over", 0x65ac55, 4, true},
          {"lift_distance", 0x65ab94, 4, true},
          {"rear_z", 0x65abca, 4, true},
          {"roadside_x", 0x65b6cf, 2, true},
          {"roadside_height", 0x65b6db, 2, true},
          {"roadside_far", 0x65b6e5, 4, true},
          {"roadside_near", 0x65b727, 4, true},
          {"intro_path", 0x650cb3, 1, true},
          {"intro_speed", 0x650cac, 4, true},
          {"hit_path", 0x65622c, 1, true},
          {"hit_speed", 0x656213, 4, true},
          {"story_camera_path", 0x650ed1, 1, true},
          {"story_camera_speed", 0x650eca, 4, true},
          {"story_cloud_path", 0x650e55, 1, true},
          {"story_truck_path", 0x650ebb, 1, true},
          {"story_ball_path", 0x650e88, 1, true},
          {"story_cloud_x", 0x650e46, 4, true},
          {"story_cloud_z", 0x650e50, 4, true},
          {"story_truck_x", 0x650ea3, 4, true},
          {"story_truck_z", 0x650ead, 4, true},
          {"story_ball_x", 0x650e70, 4, true},
          {"story_ball_z", 0x650e7a, 4, true},
          {"story_brake_after", 0x651145, 4, true},
          {"story_brake", 0x65115c, 1, true},
          {"story_frames", 0x651294, 4, true},
          {"arcade_camera_path", 0x650f34, 1, true},
          {"arcade_camera_speed", 0x650f2d, 4, true},
          {"arcade_brake_after", 0x650fd8, 1, true},
          {"arcade_brake", 0x650feb, 1, true},
          {"arcade_jump_frame", 0x65102e, 1, true},
          {"arcade_cloud_back", 0x651089, 4, true},
          {"arcade_truck_forward", 0x65109a, 4, true},
          {"arcade_frames", 0x6510fd, 4, true},
          {"arcade_cloud_pose", 0x650f1e, 4, true},
          {"arcade_truck_pose", 0x650f28, 4, true},
          {"story_cloud_pose", 0x653ebb, 4, true},
          {"story_truck_pose", 0x653ec5, 4, true},
          {"cloud_pose_length", 0x654ad5, 4, true},
          {"truck_pose_length", 0x654d19, 4, true},
          {"cloud_pose_animation", 0x654acd, 4, true},
          {"truck_pose_animation", 0x654d11, 4, true},
          {"drift_x", 0x653b2b, 4, true},
          {"drift_z", 0x653b3d, 4, true},
          {"steer_min", 0x653af7, 4, true},
          {"steer_max", 0x653ada, 4, true},
          {"sound_motor_ball", 0x650e04, 4, true},
          {"sound_brake", 0x651066, 4, true},
          {"sound_defeat", 0x6561a0, 4, true},
          {"story_brake_sound", 0x6511e0, 4, true},
          // The loops that start with the chase (0x65056d, 0x65057e), the farthest that counts for their
          // volume (0x65a6f7), when the brakes of the endings are silenced (0x6510aa, 0x65123e) and when
          // the sounds fade out (0x65100a, 0x65117c), and how long that takes (0x651634).
          {"sound_bike_loop", 0x65056e, 4, true},
          {"sound_enemy_loop", 0x65057f, 4, true},
          {"sound_distance_max", 0x65a6f7, 1, true},
          {"sound_silence_arcade", 0x6510aa, 1, true},
          {"sound_silence_story", 0x65123e, 4, true},
          {"sound_fade_arcade", 0x65100a, 4, true},
          {"sound_fade_story", 0x65117c, 4, true},
          {"sound_fade_time", 0x651634, 4, true},
          // The sounds of the sword (0x65482e, 0x654979), of a collision (0x655e79), the pop of the engine of
          // Cloud (0x654a64), the frames that each one keeps its channel from playing another (0x65482a,
          // 0x654975, 0x655e75, 0x65619b), how loud a collision is (0x655e88), and how often and how soon
          // again the pop comes (0x654a49, 0x654a74).
          {"sound_swing", 0x65482f, 1, true},
          {"sound_swing_lock", 0x65482b, 1, true},
          {"sound_hit", 0x65497a, 1, true},
          {"sound_hit_lock", 0x654976, 1, true},
          {"sound_collision", 0x655e7a, 4, true},
          {"sound_collision_lock", 0x655e76, 1, true},
          {"sound_collision_volume", 0x655e89, 1, true},
          {"sound_defeat_lock", 0x65619c, 1, true},
          {"sound_pop", 0x654a65, 4, true},
          {"sound_pop_chance", 0x654a4a, 4, true},
          {"sound_pop_wait", 0x654a7a, 4, true},
          // Units of road built before the chase starts, which its clock counts.
          {"road_prebuilt", 0x657142, 1, true},
        };
        return operands;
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
        for (const Operand& operand : Operands()) tables.rules[operand.name] = ReadOperand(exe, operand);
        while (tables.models.size() < MAX_MODELS){
            const uint32_t entry = MODEL_TABLE + static_cast<uint32_t>(tables.models.size()) * MODEL_SIZE;
            Model model;
            model.name = ReadName(exe, exe.ReadDword(entry));
            if (model.name.empty()) break;
            for (int i = 0; i < MODEL_ANIMATIONS; ++ i){
                const std::string animation = ReadName(exe, exe.ReadDword(entry + ANIMATIONS_OFFSET + i * 4));
                if (animation.empty()) break;
                model.animations.push_back(animation);
            }
            tables.models.push_back(model);
        }
        if (tables.models.empty()) throw std::runtime_error("ff7.exe doesn't have the models of the chase");
        tables.pieces = ReadNames(exe, PIECE_TABLE);
        tables.asphalt = ReadNames(exe, ASPHALT_TABLE);
        tables.barriers = ReadNames(exe, BARRIER_TABLE);
        for (const uint32_t address : BACKGROUND)
            tables.background.push_back(ReadOperand(exe, {"background", address, 4, true}));
        tables.model_scale = ReadFloat(exe, MODEL_SCALE);
        tables.piece_scale = ReadFloat(exe, PIECE_SCALE);
        tables.background_scale = ReadFloat(exe, BACKGROUND_SCALE);
        tables.background_drop = ReadFloat(exe, BACKGROUND_DROP);
        tables.camera_fov = ReadFloat(exe, CAMERA_FOV);
        return tables;
    }

    Tables Read(const ExeImage& exe){
        if (!IsKnownVersion(exe))
            throw std::runtime_error("The code of the motorbike chase in ff7.exe is not of a known version");
        return ReadTables(exe);
    }
}
