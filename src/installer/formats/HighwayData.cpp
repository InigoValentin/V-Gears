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

#include <sstream>
#include <stdexcept>
#include "installer/formats/HighwayData.h"

namespace HighwayData{

    namespace{

        const unsigned int STORY_ROAD = 15;
        const unsigned int STORY_TIMELINE = 17;
        const unsigned int ARCADE_ROAD = 29;
        const unsigned int ARCADE_TIMELINE = 31;
        /** The blocks of the patterns of scenery, followed by those of its lists. */
        const unsigned int STORY_SCENERY = 4;
        const unsigned int ARCADE_SCENERY = 18;
        const unsigned int STREAMS = 10;
        const size_t RECORD_SIZE = 12;
        /** Bytes of each step of a pattern of scenery, of which the first one is the piece. */
        const size_t SCENERY_STEP = 3;
        /** The events that show and hide each layer of the background. */
        const unsigned int LAYER_ON[] = {10, 12, 16, 25};
        const unsigned int LAYER_OFF[] = {11, 13, 17, 26};
        /** Where the width is in an entry of the road. */
        const size_t ROAD_WIDTH_OFFSET = 8;
        const unsigned int TIMELINE_END = 0xFFFF;
        /** Event of the timeline after which the enemies leave. */
        const unsigned int ENEMIES_LEAVE = 8;
        /** Event that brings the Motor Ball. */
        const unsigned int MOTOR_BALL = 14;
        /** Events of the camera: a roadside view, back to the chase, the opening path and a closer view. */
        const unsigned int ROADSIDE_FAR = 5;
        const unsigned int CHASE_CAMERA = 6;
        const unsigned int INTRO_CAMERA = 18;
        const unsigned int ROADSIDE_NEAR = 19;
        /** Events that start the ending of the story and of the arcade. */
        const unsigned int STORY_ENDING = 20;
        const unsigned int ARCADE_ENDING = 21;
        /** Event that takes Cloud to a side of the road. */
        const unsigned int STEER_CLOUD = 28;
        /** The blocks of the recorded paths: their lengths, where they start and their frames. */
        const unsigned int PATH_COUNTS = 32;
        const unsigned int PATH_STARTS = 33;
        const unsigned int PATH_FRAMES = 34;
        const unsigned int PATHS = 10;
        const size_t PATH_FRAME_SIZE = 8;
        const unsigned int MAX_PATH_LENGTH = 4096;

        unsigned int Read16(const std::vector<u8>& data, const size_t offset){
            if (offset + 2 > data.size()) throw std::runtime_error("The data is too short");
            return data[offset] | data[offset + 1] << 8;
        }

        unsigned int Read32(const std::vector<u8>& data, const size_t offset){
            return Read16(data, offset) | Read16(data, offset + 2) << 16;
        }

        size_t Block(const std::vector<u8>& addresses, const unsigned int index){
            return Read32(addresses, index * 4) - Read32(addresses, 0);
        }

        int ReadSigned16(const std::vector<u8>& data, const size_t offset){
            return static_cast<s16>(Read16(data, offset));
        }

        unsigned int Read8(const std::vector<u8>& data, const size_t offset){
            if (offset >= data.size()) throw std::runtime_error("The data is too short");
            return data[offset];
        }

        /**
         * A block of patterns: their number, the length of each one, the offset of each one, and the steps.
         */
        std::vector<std::vector<int>> ReadPatterns(
          const std::vector<u8>& data, const size_t start, const size_t step
        ){
            const unsigned int count = Read8(data, start);
            std::vector<std::vector<int>> patterns(count);
            for (unsigned int i = 0; i < count; ++ i){
                const unsigned int length = Read8(data, start + 1 + i);
                const size_t offset = start + Read16(data, start + 1 + count + 2 * i);
                for (unsigned int j = 0; j < length; ++ j)
                    patterns[i].push_back(static_cast<int>(Read8(data, offset + j * step)));
            }
            return patterns;
        }

        /** Follows one of the lists of scenery along the road. */
        void ReadStream(
          const std::vector<u8>& data, const size_t start, const size_t end, const unsigned int stream,
          const std::vector<std::vector<int>>& patterns, const int units, std::vector<Piece>& pieces
        ){
            int unit = 0;
            for (size_t record = start; unit < units && record + RECORD_SIZE <= end; record += RECORD_SIZE){
                const unsigned int pattern = Read16(data, record) & 0xFF;
                if (pattern >= patterns.size() || patterns[pattern].empty())
                    throw std::runtime_error("The scenery uses a pattern that isn't there");
                Piece piece;
                piece.stream = static_cast<int>(stream);
                const unsigned int repeats = Read16(data, record + 2);
                piece.x = ReadSigned16(data, record + 4);
                piece.height = ReadSigned16(data, record + 6);
                piece.flags = static_cast<int>(Read16(data, record + 8));
                piece.yaw = ReadSigned16(data, record + 10);
                for (unsigned int i = 0; i < repeats && unit < units; ++ i){
                    for (const int number : patterns[pattern]){
                        if (unit >= units) break;
                        piece.unit = unit;
                        piece.piece = number;
                        // Without a piece, the second flag keeps the height of the road there.
                        if (number != 0 || (piece.flags & 2) != 0) pieces.push_back(piece);
                        ++ unit;
                    }
                }
            }
        }

        Chase ReadChase(
          const std::vector<u8>& addresses, const std::vector<u8>& data,
          const unsigned int road, const unsigned int timeline, const int timeline_delay
        ){
            Chase chase;
            chase.road_width = static_cast<int>(Read16(data, Block(addresses, road) + ROAD_WIDTH_OFFSET));
            // Pairs of time and type of event.
            for (size_t offset = Block(addresses, timeline);; offset += 8){
                const unsigned int time = Read32(data, offset);
                if (time == TIMELINE_END) break;
                chase.duration = static_cast<int>(time) + timeline_delay;
                const unsigned int type = Read32(data, offset + 4);
                if (chase.enemies_leave == 0 && type == ENEMIES_LEAVE) chase.enemies_leave = chase.duration;
                if (type == MOTOR_BALL) chase.motor_ball = chase.duration;
                if (chase.ending == 0 && (type == STORY_ENDING || type == ARCADE_ENDING))
                    chase.ending = chase.duration;
                if (type == STEER_CLOUD) chase.steer = chase.duration;
                if (type == ROADSIDE_FAR) chase.cameras.push_back({chase.duration, CameraEvent::ROADSIDE_FAR});
                if (type == ROADSIDE_NEAR) chase.cameras.push_back({chase.duration, CameraEvent::ROADSIDE_NEAR});
                if (type == CHASE_CAMERA) chase.cameras.push_back({chase.duration, CameraEvent::CHASE});
                if (type == INTRO_CAMERA) chase.cameras.push_back({chase.duration, CameraEvent::INTRO});
            }
            if (chase.enemies_leave == 0) chase.enemies_leave = chase.duration;
            return chase;
        }

        void WriteNames(std::ostringstream& out, const char* name, const std::vector<std::string>& names){
            out << "    " << name << " = {";
            for (size_t i = 0; i < names.size(); ++ i) out << (i > 0 ? ", " : "") << '"' << names[i] << '"';
            out << "},\n";
        }

        void WriteTrack(std::ostringstream& out, const Track& track){
            out << "        road = {\n";
            for (const Stretch& s : track.road){
                out << "            {" << s.turn << ", " << s.radius << ", " << s.length << ", " << s.bank << ", "
                  << s.pitch << ", " << s.width << ", " << s.surface << "},\n";
            }
            out << "        },\n        surfaces = {\n";
            for (const std::vector<int>& surface : track.surfaces){
                out << "            {";
                for (size_t i = 0; i < surface.size(); ++ i) out << (i > 0 ? ", " : "") << surface[i];
                out << "},\n";
            }
            // One list of numbers, seven per piece: unit, stream, piece, x, height, flags and yaw.
            out << "        },\n        pieces = {\n";
            for (const Piece& p : track.pieces){
                out << "            " << p.unit << ", " << p.stream << ", " << p.piece << ", " << p.x << ", "
                  << p.height << ", " << p.flags << ", " << p.yaw << ",\n";
            }
            out << "        },\n        switches = {\n";
            for (const Switch& s : track.switches)
                out << "            {" << s.time << ", " << s.layer << ", " << (s.on ? "true" : "false") << "},\n";
            out << "        },\n";
        }

        void WriteChase(std::ostringstream& out, const char* name, const Chase& chase, const Track& track){
            out << "    " << name << " = {duration = " << chase.duration << ", enemies_leave = "
              << chase.enemies_leave << ", motor_ball = " << chase.motor_ball << ", road_width = " << chase.road_width
              << ", ending = " << chase.ending << ", steer = " << chase.steer << ",\n";
            // The changes of the camera: units of road and kind.
            out << "        cameras = {";
            for (size_t i = 0; i < chase.cameras.size(); ++ i){
                out << (i > 0 ? ", " : "") << "{" << chase.cameras[i].time << ", " << chase.cameras[i].kind << "}";
            }
            out << "},\n";
            WriteTrack(out, track);
            out << "    },\n";
        }
    }

    Data Read(
      const std::vector<u8>& addresses, const std::vector<u8>& data, const int timeline_delay
    ){
        Data result;
        result.story = ReadChase(addresses, data, STORY_ROAD, STORY_TIMELINE, timeline_delay);
        result.arcade = ReadChase(addresses, data, ARCADE_ROAD, ARCADE_TIMELINE, timeline_delay);
        return result;
    }

    std::vector<Path> ReadPaths(const std::vector<u8>& addresses, const std::vector<u8>& data){
        const size_t counts = Block(addresses, PATH_COUNTS);
        const size_t starts = Block(addresses, PATH_STARTS);
        const size_t frames = Block(addresses, PATH_FRAMES);
        std::vector<Path> paths(PATHS);
        for (unsigned int i = 0; i < PATHS; ++ i){
            const unsigned int count = Read32(data, counts + i * 4);
            if (count > MAX_PATH_LENGTH) throw std::runtime_error("A path of the chase is too long");
            // They are given as addresses, of which only the distance to the first one matters.
            const size_t start = frames + (Read32(data, starts + i * 4) - Read32(data, starts));
            for (unsigned int frame = 0; frame < count; ++ frame){
                for (unsigned int axis = 0; axis < 3; ++ axis)
                    paths[i].push_back(ReadSigned16(data, start + frame * PATH_FRAME_SIZE + axis * 2));
            }
        }
        return paths;
    }

    Track ReadTrack(
      const std::vector<u8>& addresses, const std::vector<u8>& data, const bool arcade, const int units,
      const int timeline_delay
    ){
        Track track;
        const unsigned int road = arcade ? ARCADE_ROAD : STORY_ROAD;
        const size_t road_end = Block(addresses, road + 1);
        for (size_t record = Block(addresses, road); record + RECORD_SIZE <= road_end; record += RECORD_SIZE){
            Stretch stretch;
            stretch.turn = static_cast<int>(Read8(data, record));
            stretch.radius = static_cast<int>(Read8(data, record + 1));
            stretch.length = static_cast<int>(Read16(data, record + 2));
            if (stretch.length == 0) break;
            stretch.bank = ReadSigned16(data, record + 4);
            stretch.pitch = ReadSigned16(data, record + 6);
            stretch.width = static_cast<int>(Read16(data, record + ROAD_WIDTH_OFFSET));
            stretch.surface = static_cast<int>(Read16(data, record + 10));
            track.road.push_back(stretch);
        }
        track.surfaces = ReadPatterns(data, Block(addresses, road + 1), 1);

        const unsigned int scenery = arcade ? ARCADE_SCENERY : STORY_SCENERY;
        const std::vector<std::vector<int>> patterns
          = ReadPatterns(data, Block(addresses, scenery), SCENERY_STEP);
        for (unsigned int stream = 0; stream < STREAMS; ++ stream){
            const unsigned int block = scenery + 1 + stream;
            ReadStream(
              data, Block(addresses, block), Block(addresses, block + 1), stream, patterns, units, track.pieces
            );
        }

        for (size_t offset = Block(addresses, arcade ? ARCADE_TIMELINE : STORY_TIMELINE);; offset += 8){
            const unsigned int time = Read32(data, offset);
            if (time == TIMELINE_END) break;
            const unsigned int type = Read32(data, offset + 4);
            for (int layer = 0; layer < 4; ++ layer){
                if (type != LAYER_ON[layer] && type != LAYER_OFF[layer]) continue;
                track.switches.push_back(
                  {static_cast<int>(time) + timeline_delay, layer, type == LAYER_ON[layer]}
                );
            }
        }
        return track;
    }

    std::string ToLua(const Data& data, const HighwayExe::Tables& exe){
        std::ostringstream out;
        out << "-- The motorbike chase, from the data of the game and ff7.exe. The times are units of road.\n"
          << "HighwayData = {\n";
        WriteChase(out, "story", data.story, data.story_track);
        WriteChase(out, "arcade", data.arcade, data.arcade_track);
        // The names of the files of the scenery, by their number from 0.
        WriteNames(out, "piece_names", exe.pieces);
        WriteNames(out, "asphalt", exe.asphalt);
        WriteNames(out, "barriers", exe.barriers);
        out << "    background = {";
        for (size_t i = 0; i < exe.background.size(); ++ i) out << (i > 0 ? ", " : "") << exe.background[i];
        out << "},\n    model_scale = " << exe.model_scale << ",\n    piece_scale = " << exe.piece_scale << ",\n    background_scale = " << exe.background_scale
          << ",\n    background_drop = " << exe.background_drop << ",\n";
        // The recorded paths, numbered from 0 as ff7.exe does: x, y and z for each frame.
        out << "    camera_fov = " << exe.camera_fov << ",\n    paths = {\n";
        for (const Path& path : data.paths){
            out << "        {";
            for (size_t i = 0; i < path.size(); ++ i) out << (i > 0 ? ", " : "") << path[i];
            out << "},\n";
        }
        out << "    },\n";
        out << "    rules = {\n";
        for (const auto& rule : exe.rules) out << "        " << rule.first << " = " << rule.second << ",\n";
        out << "    },\n    models = {\n";
        for (const HighwayExe::Model& model : exe.models){
            out << "        {name = \"" << model.name << "\", animations = {";
            for (size_t i = 0; i < model.animations.size(); ++ i)
                out << (i > 0 ? ", " : "") << '"' << model.animations[i] << '"';
            out << "}},\n";
        }
        out << "    },\n}\n";
        return out.str();
    }
}
