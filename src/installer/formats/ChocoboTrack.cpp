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
#include <stdexcept>
#include "installer/formats/ChocoboTrack.h"

namespace{

    /** Reads the file in order. */
    class Reader{

        public:

            explicit Reader(const std::vector<uint8_t>& data): data_(data){}

            size_t Position() const{return position_;}

            /** Moves to a place of the file. */
            void Seek(const size_t position){position_ = position;}

            /** Takes bytes. */
            const uint8_t* Take(const size_t size){
                if (position_ + size > data_.size()) throw std::runtime_error("chocobo.wat ends too soon");
                const uint8_t* bytes = data_.data() + position_;
                position_ += size;
                return bytes;
            }

            uint16_t U16(){
                const uint8_t* bytes = Take(2);
                return static_cast<uint16_t>(bytes[0] | bytes[1] << 8);
            }

            /** Takes a tag, that has to be at this place. */
            void Tag(const std::string& name, const char letter){
                const std::string expected = std::string(1, letter) + name;
                const uint8_t* bytes = Take(expected.size());
                if (std::memcmp(bytes, expected.data(), expected.size()) != 0)
                    throw std::runtime_error("chocobo.wat has no " + expected + " where it should be");
            }

        private:

            const std::vector<uint8_t>& data_;
            size_t position_ = 0;
    };

    int16_t S16(const uint8_t* bytes){return static_cast<int16_t>(bytes[0] | bytes[1] << 8);}

    std::array<int16_t, 3> Point(const uint8_t* bytes){return {S16(bytes), S16(bytes + 2), S16(bytes + 4)};}

    ChocoboTrack::Track ReadTrack(Reader& reader, const char letter){
        ChocoboTrack::Track track;
        const size_t count = reader.U16();
        for (size_t i = 0; i < count; ++ i){
            const uint8_t* bytes = reader.Take(24);
            ChocoboTrack::Guide guide;
            guide.left = Point(bytes);
            guide.right = Point(bytes + 8);
            std::memcpy(guide.extra.data(), bytes + 16, 8);
            track.guides.push_back(guide);
        }
        reader.Tag("GUIDE", letter);
        const uint8_t* lanes = reader.Take(count * 8);
        for (size_t i = 0; i < count; ++ i){
            std::array<uint8_t, 8> lane;
            std::memcpy(lane.data(), lanes + i * 8, 8);
            track.lanes.push_back(lane);
        }
        reader.Tag("MAPPOINTE", letter);
        reader.Take(reader.U16() * 2);
        reader.Tag("MAPTABLE", letter);
        reader.Take(reader.U16() * 4);
        reader.Tag("DOMEG3", letter);
        const size_t dome = reader.U16();
        for (size_t i = 0; i < dome; ++ i){
            const uint8_t* bytes = reader.Take(36);
            ChocoboTrack::Polygon polygon;
            for (int v = 0; v < 3; ++ v) polygon.vertices[v] = Point(bytes + v * 8);
            // The sky has the colours of its vertices, that the race changes; the file has them white.
            polygon.colour = {bytes[24], bytes[26], bytes[28]};
            track.dome.push_back(polygon);
        }
        reader.Tag("DG3", letter);
        const size_t triangles = reader.U16();
        const uint8_t* bytes = reader.Take(triangles * 28);
        for (size_t i = 0; i < triangles; ++ i, bytes += 28){
            // After the triangles, the file has what was in the memory.
            if (bytes[27] != 0x30 && bytes[27] != 0x32) break;
            ChocoboTrack::Polygon polygon;
            for (int v = 0; v < 3; ++ v) polygon.vertices[v] = Point(bytes + v * 8);
            polygon.colour = {bytes[24], bytes[25], bytes[26]};
            polygon.colours[0] = polygon.colour;
            polygon.colours[1] = {bytes[6], bytes[7], bytes[14]};
            polygon.colours[2] = {bytes[22], bytes[23], bytes[15]};
            polygon.translucent = bytes[27] == 0x32;
            track.polygons.push_back(polygon);
        }
        reader.Tag("DG4", letter);
        const size_t quads = reader.U16();
        bytes = reader.Take(quads * 40);
        for (size_t i = 0; i < quads; ++ i, bytes += 40){
            if (bytes[39] != 0x38 && bytes[39] != 0x3a) break;
            ChocoboTrack::Polygon polygon;
            polygon.quad = true;
            for (int v = 0; v < 4; ++ v) polygon.vertices[v] = Point(bytes + v * 8);
            polygon.colour = {bytes[36], bytes[37], bytes[38]};
            polygon.colours[0] = polygon.colour;
            polygon.colours[1] = {bytes[22], bytes[23], bytes[15]};
            polygon.colours[2] = {bytes[30], bytes[31], bytes[35]};
            polygon.colours[3] = {bytes[32], bytes[33], bytes[34]};
            polygon.translucent = bytes[39] == 0x3a;
            track.polygons.push_back(polygon);
        }
        reader.Tag("SPRITE", letter);
        const size_t sprites = reader.U16();
        bytes = reader.Take(sprites * 40);
        // The sprites take 22 bytes of the 40 that the file keeps for each; the rest is what was in memory.
        for (size_t i = 0; i < sprites; ++ i){
            if ((i + 1) * 22 > sprites * 40) break;
            const uint8_t* record = bytes + i * 22;
            ChocoboTrack::Sprite sprite;
            sprite.position = Point(record);
            sprite.palette = static_cast<uint16_t>(record[6] | record[7] << 8);
            sprite.width = S16(record + 10);
            sprite.height = S16(record + 12);
            track.sprites.push_back(sprite);
        }
        return track;
    }
}

std::array<ChocoboTrack::Track, 2> ChocoboTrack::Read(const std::vector<uint8_t>& data){
    Reader reader(data);
    std::array<Track, 2> tracks;
    tracks[0] = ReadTrack(reader, 'L');
    // The short track starts with its name.
    const uint8_t* name = reader.Take(5);
    if (std::memcmp(name, "SHORT", 5) != 0) throw std::runtime_error("chocobo.wat has no short track");
    tracks[1] = ReadTrack(reader, 'S');
    return tracks;
}
