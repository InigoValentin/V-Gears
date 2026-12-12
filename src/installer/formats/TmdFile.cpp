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
#include "installer/formats/TmdFile.h"

namespace{

    const uint32_t TMD_ID = 0x41;
    /** The objects have offsets from the start of their table, not addresses. */
    const uint32_t FIXP = 1;
    const size_t HEADER_SIZE = 12;
    const size_t OBJECT_SIZE = 28;
    const size_t VERTEX_SIZE = 8;

    /** The kinds of polygons that are read, by their mode: a polygon of three vertices that isn't lit. */
    const uint8_t GOURAUD_TRIANGLE = 0x31;
    const uint8_t TEXTURED_TRIANGLE = 0x25;
    /** Flag of a polygon that isn't lit by the light sources. */
    const uint8_t NOT_LIT = 1;
    /** Words of each kind, after its header. */
    const uint8_t GOURAUD_TRIANGLE_WORDS = 5;
    const uint8_t TEXTURED_TRIANGLE_WORDS = 6;

    class Reader{
        public:

            explicit Reader(const std::vector<uint8_t>& data): data_(data){}

            uint8_t U8(const size_t offset) const{
                Check(offset, 1);
                return data_[offset];
            }

            uint16_t U16(const size_t offset) const{
                Check(offset, 2);
                return static_cast<uint16_t>(data_[offset] | data_[offset + 1] << 8);
            }

            uint32_t U32(const size_t offset) const{
                Check(offset, 4);
                return static_cast<uint32_t>(data_[offset]) | static_cast<uint32_t>(data_[offset + 1]) << 8
                  | static_cast<uint32_t>(data_[offset + 2]) << 16 | static_cast<uint32_t>(data_[offset + 3]) << 24;
            }

            TmdFile::Colour Colour(const size_t offset) const{return {U8(offset), U8(offset + 1), U8(offset + 2)};}

        private:

            void Check(const size_t offset, const size_t size) const{
                if (offset > data_.size() || size > data_.size() - offset)
                    throw std::runtime_error("The TMD file ends too soon");
            }

            const std::vector<uint8_t>& data_;
    };

    std::string Hex(const unsigned int value){
        std::ostringstream text;
        text << "0x" << std::hex << value;
        return text.str();
    }
}

TmdFile::TmdFile(const std::vector<uint8_t>& data){
    const Reader file(data);
    if (file.U32(0) != TMD_ID) throw std::runtime_error("Not a TMD file");
    if ((file.U32(4) & FIXP) != 0) throw std::runtime_error("The TMD file has addresses instead of offsets");
    const uint32_t count = file.U32(8);
    // Each object takes at least its entry in the table.
    if (count > data.size() / OBJECT_SIZE) throw std::runtime_error("The TMD file has too many objects");
    for (uint32_t i = 0; i < count; ++ i){
        const size_t entry = HEADER_SIZE + i * OBJECT_SIZE;
        const size_t vertex_start = HEADER_SIZE + file.U32(entry);
        const uint32_t vertex_count = file.U32(entry + 4);
        const size_t polygon_start = HEADER_SIZE + file.U32(entry + 16);
        const uint32_t polygon_count = file.U32(entry + 20);
        Object object;
        if (vertex_count > data.size() / VERTEX_SIZE) throw std::runtime_error("The TMD file has too many vertices");
        for (uint32_t v = 0; v < vertex_count; ++ v){
            const size_t offset = vertex_start + v * VERTEX_SIZE;
            object.vertices.push_back({
              static_cast<int16_t>(file.U16(offset)), static_cast<int16_t>(file.U16(offset + 2)),
              static_cast<int16_t>(file.U16(offset + 4))
            });
        }
        size_t offset = polygon_start;
        for (uint32_t p = 0; p < polygon_count; ++ p){
            const uint8_t words = file.U8(offset + 1);
            const uint8_t flags = file.U8(offset + 2);
            const uint8_t mode = file.U8(offset + 3);
            const size_t body = offset + 4;
            Triangle triangle;
            size_t indices = 0;
            if (mode == GOURAUD_TRIANGLE && (flags & NOT_LIT) != 0 && words == GOURAUD_TRIANGLE_WORDS){
                for (size_t c = 0; c < 3; ++ c) triangle.colours[c] = file.Colour(body + c * 4);
                indices = body + 12;
            }
            else if (mode == TEXTURED_TRIANGLE && (flags & NOT_LIT) != 0 && words == TEXTURED_TRIANGLE_WORDS){
                triangle.textured = true;
                for (size_t c = 0; c < 3; ++ c){
                    triangle.u[c] = file.U8(body + c * 4);
                    triangle.v[c] = file.U8(body + c * 4 + 1);
                }
                triangle.palette = file.U16(body + 2);
                triangle.page = file.U16(body + 6);
                triangle.colours.fill(file.Colour(body + 12));
                indices = body + 16;
            }
            else{
                throw std::runtime_error(
                  "The TMD file has a polygon of mode " + Hex(mode) + " and flags " + Hex(flags)
                  + ", which isn't read"
                );
            }
            for (size_t c = 0; c < 3; ++ c){
                triangle.vertices[c] = file.U16(indices + c * 2);
                if (triangle.vertices[c] >= object.vertices.size())
                    throw std::runtime_error("A polygon of the TMD file uses a vertex that its object doesn't have");
            }
            object.triangles.push_back(triangle);
            offset = body + static_cast<size_t>(words) * 4;
        }
        objects_.push_back(std::move(object));
    }
}
