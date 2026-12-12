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
#include <stdexcept>
#include <boost/test/unit_test.hpp>
#include "installer/formats/SnowboardExe.h"
#include "installer/formats/SnowboardModels.h"
#include "installer/formats/TmdFile.h"

namespace{

    void Put(std::vector<uint8_t>& data, const uint32_t value, const int size){
        for (int i = 0; i < size; ++ i) data.push_back(static_cast<uint8_t>(value >> (8 * i)));
    }

    /**
     * A TMD file with one object: three vertices, a triangle with colours and a textured one, in the texture page
     * 0x15 (x 320, y 256, 4 bits) and with u from 64.
     */
    std::vector<uint8_t> MakeTmd(const uint8_t mode = 0x31){
        std::vector<uint8_t> data;
        Put(data, 0x41, 4);
        Put(data, 0, 4);
        Put(data, 1, 4);
        // The object: vertices after its entry, polygons after them.
        Put(data, 28, 4);
        Put(data, 3, 4);
        Put(data, 0, 4);
        Put(data, 0, 4);
        Put(data, 28 + 3 * 8, 4);
        Put(data, 2, 4);
        Put(data, 0, 4);
        for (const int16_t v : {1, -2, 3, 0, 4, 5, -6, 0, 7, 8, 9, 0}) Put(data, static_cast<uint16_t>(v), 2);
        // Gouraud triangle: header, three colours, the vertices.
        Put(data, 0x00010506 | static_cast<uint32_t>(mode) << 24, 4);
        for (const uint32_t colour : {0x00FF0000u, 0x0000FF00u, 0x000000FFu}) Put(data, colour, 4);
        Put(data, 0x00010000, 4);
        Put(data, 0x00000002, 4);
        // Textured triangle: header, u v and palette, u v and page, u v, colour, the vertices.
        Put(data, 0x25010607, 4);
        Put(data, 0x78800040, 4);
        Put(data, 0x00150142, 4);
        Put(data, 0x00000243, 4);
        Put(data, 0x00808080, 4);
        Put(data, 0x00000002, 4);
        Put(data, 0x00000001, 4);
        return data;
    }
}

BOOST_AUTO_TEST_CASE(TmdFileReadsTrianglesWithColoursAndTextures){
    const TmdFile tmd(MakeTmd());
    BOOST_REQUIRE_EQUAL(tmd.GetObjects().size(), 1u);
    const TmdFile::Object& object = tmd.GetObjects()[0];
    BOOST_REQUIRE_EQUAL(object.vertices.size(), 3u);
    BOOST_CHECK_EQUAL(object.vertices[1].z, -6);
    BOOST_CHECK_EQUAL(object.vertices[0].y, -2);
    BOOST_REQUIRE_EQUAL(object.triangles.size(), 2u);
    const TmdFile::Triangle& gouraud = object.triangles[0];
    BOOST_CHECK(!gouraud.textured);
    BOOST_CHECK_EQUAL(gouraud.vertices[1], 1);
    BOOST_CHECK_EQUAL(gouraud.vertices[2], 2);
    BOOST_CHECK_EQUAL(gouraud.colours[1].g, 0xFF);
    BOOST_CHECK_EQUAL(gouraud.colours[2].r, 0xFF);
    const TmdFile::Triangle& textured = object.triangles[1];
    BOOST_CHECK(textured.textured);
    BOOST_CHECK_EQUAL(textured.u[0], 0x40);
    BOOST_CHECK_EQUAL(textured.v[1], 0x01);
    BOOST_CHECK_EQUAL(textured.u[2], 0x43);
    BOOST_CHECK_EQUAL(textured.palette, 0x7880);
    BOOST_CHECK_EQUAL(textured.PageX(), 320);
    BOOST_CHECK_EQUAL(textured.PageY(), 256);
    BOOST_CHECK_EQUAL(textured.Bits(), 4);
    BOOST_CHECK_EQUAL(textured.vertices[0], 2);
}

BOOST_AUTO_TEST_CASE(TmdFileRefusesPolygonsItDoesNotRead){
    // A lit triangle with colours (mode 0x30).
    BOOST_CHECK_THROW(TmdFile tmd(MakeTmd(0x30)), std::runtime_error);
    std::vector<uint8_t> data = MakeTmd();
    data.resize(data.size() - 6);
    BOOST_CHECK_THROW(TmdFile tmd(data), std::runtime_error);
}

BOOST_AUTO_TEST_CASE(SnowboardModelsFindTheTextureOfATriangle){
    const TmdFile tmd(MakeTmd());
    const TmdFile::Triangle& triangle = tmd.GetObjects()[0].triangles[1];
    SnowboardExe::Texture left{"left", 4, 320, 256, 16, 64, false};
    SnowboardExe::Texture right{"right", 4, 336, 256, 16, 64, false};
    // u 64 to 67 is in the second texture, 16 units (64 pixels) to the right of the page.
    SnowboardModels::TextureCoordinates place = SnowboardModels::Locate(triangle, {left, right});
    BOOST_CHECK_EQUAL(place.texture, 1);
    BOOST_CHECK_EQUAL(place.x[0], 0);
    BOOST_CHECK_EQUAL(place.x[2], 3);
    BOOST_CHECK_EQUAL(place.y[1], 1);
    // Two textures in the same place can't be told apart, but of the ones loaded in another way (the colours of
    // the balloons), which share their place, the first is taken.
    BOOST_CHECK_EQUAL(SnowboardModels::Locate(triangle, {left, right, right}).texture, -1);
    right.special = true;
    BOOST_CHECK_EQUAL(SnowboardModels::Locate(triangle, {left, right, right}).texture, 1);
}

BOOST_AUTO_TEST_CASE(SnowboardModelsPlaceTrianglesInTheirTextures){
    const TmdFile tmd(MakeTmd());
    const TmdFile::Triangle& triangle = tmd.GetObjects()[0].triangles[1];
    SnowboardExe::Texture left{"left", 4, 320, 256, 16, 64, false};
    SnowboardExe::Texture right{"right", 4, 336, 256, 16, 64, false};
    const SnowboardModels::TextureCoordinates place = SnowboardModels::Locate(triangle, {left, right});
    // Made up: frames 40 wide, the last place 159, below when a bit of 0x7f is set; the corners of the whole
    // texture; the second texture mirrored in the Gold Saucer.
    SnowboardExe::Places places;
    places.last_u = 159;
    places.frame_width = 40;
    places.below_mask = 0x7f;
    places.corners = {{{0, 0}, {0, 1}, {1, 0}, {1, 1}}};
    places.mirrored = 1;
    places.mirror = 1;
    // In the pixels of a texture of 64 by 128, with the middle of the pixel.
    auto places_in = SnowboardModels::Normalise(triangle, place, {left, right}, places, 64, 128, false);
    BOOST_CHECK_CLOSE(places_in[0][0], 0.5f / 64, 0.01f);
    BOOST_CHECK_CLOSE(places_in[2][0], 3.5f / 64, 0.01f);
    const auto mirrored = SnowboardModels::Normalise(triangle, place, {left, right}, places, 64, 128, true);
    BOOST_CHECK_CLOSE(mirrored[0][0], 1 - 0.5f / 64, 0.01f);
    BOOST_CHECK_CLOSE(mirrored[0][1], places_in[0][1], 0.01f);
    // The textures loaded in another way take a corner: u 64 isn't the first of a frame, so the right.
    right.special = true;
    const auto corners = SnowboardModels::Normalise(triangle, place, {left, right}, places, 64, 128, false);
    BOOST_CHECK_EQUAL(corners[0][0], 1.0f);
}

namespace{

    void Write(ExeImage::Section& section, const uint32_t address, const uint32_t value, const int size){
        for (int i = 0; i < size; ++ i) section.data[address - section.address + i] = static_cast<uint8_t>(value >> (8 * i));
    }

    /**
     * An executable with the operands the tables are read from, and the tables: two textures of 0x4c bytes, the
     * second one loaded in another way, and a course of one block and one track of two blocks, which the story and
     * the Gold Saucer share.
     */
    ExeImage SnowboardImage(){
        ExeImage::Section setup{0x719100, std::vector<uint8_t>(0x200, 0)};
        ExeImage::Section course_code{0x71ce00, std::vector<uint8_t>(0xa00, 0)};
        ExeImage::Section code{0x728000, std::vector<uint8_t>(0x200, 0)};
        ExeImage::Section clear{0x718e00, std::vector<uint8_t>(0x100, 0)};
        ExeImage::Section loader{0x722d00, std::vector<uint8_t>(0x200, 0)};
        ExeImage::Section sky{0x723d00, std::vector<uint8_t>(0x200, 0)};
        ExeImage::Section data{0x953b00, std::vector<uint8_t>(0x200, 0)};
        ExeImage::Section course{0x960000, std::vector<uint8_t>(0x1200, 0)};
        Write(code, 0x72805e, 0x953b60, 4);
        Write(code, 0x728044, 0x4c, 1);
        Write(code, 0x728038, 2, 1);
        Write(code, 0x72815d, 1, 1);
        Write(code, 0x728163, 1, 1);
        const char name[] = "ki0.tim";
        std::copy(name, name + sizeof(name), data.data.begin() + 0x1c0);
        for (uint32_t entry : {0x953b60u, 0x953bacu}){
            Write(data, entry + 0x10, 320, 4);
            Write(data, entry + 0x14, 256, 4);
            Write(data, entry + 0x18, 32, 4);
            Write(data, entry + 0x1c, 64, 4);
            Write(data, entry + 0x2c, 0x953cc0, 4);
        }
        Write(data, 0x953bac + 0x04, 1, 4);
        // The blocks, the table after them, the tracks and the table after them, of the story and of the Gold
        // Saucer, and the model of their poles.
        for (const uint32_t operand : {0x71920cu, 0x71915bu}) Write(setup, operand, 0x960000, 4);
        for (const uint32_t operand : {0x71921cu, 0x71916au}) Write(setup, operand, 0x960374, 4);
        for (const uint32_t operand : {0x71927au, 0x7191c8u}) Write(setup, operand, 0x961000, 4);
        for (const uint32_t operand : {0x719289u, 0x7191d8u}) Write(setup, operand, 0x961020, 4);
        Write(course_code, 0x71d714, 231, 2);
        Write(course_code, 0x71d770, 175, 2);
        Write(course_code, 0x71cef8, 0x374, 4);
        Write(course_code, 0x71d635, 2, 1);
        Write(course_code, 0x71d649, 0x9611f0, 4);
        // The block: its kind, its second point, the colour of its first point and its first triangle.
        Write(course, 0x960000, 3, 2);
        Write(course, 0x960010, 256, 2);
        Write(course, 0x960012, static_cast<uint16_t>(-5), 2);
        Write(course, 0x960014, 7, 2);
        Write(course, 0x960190, 0x30e0d0c0, 4);
        Write(course, 0x960254, 0x000708, 4);
        // The track: two blocks, no track before it, and its lists.
        Write(course, 0x961000, 2, 2);
        Write(course, 0x961003, 0xFF, 1);
        for (uint32_t i = 0; i < 6; ++ i) Write(course, 0x961008 + 4 * i, 0x961100 + 0x10 * i, 4);
        Write(course, 0x961111, 9, 1);
        Write(course, 0x961134, 0x4c4b, 4);
        Write(course, 0x961142, 113, 2);
        Write(course, 0x96115c, static_cast<uint32_t>(-140), 4);
        Write(course, 0x961160, 1536, 4);
        Write(course, 0x9611f0, 7, 2);
        Write(course, 0x9611f2, 13, 2);
        // The sky: the panorama, one band for the story and none for the Gold Saucer, and the clear colour.
        Write(sky, 0x723d2d, 2, 1);
        Write(sky, 0x723d32, 0x40, 1);
        Write(sky, 0x723d4b, 0x400, 4);
        Write(sky, 0x723dc9, 0x800040, 4);
        Write(sky, 0x723e25, 0x60, 1);
        Write(sky, 0x723e45, 1, 4);
        Write(sky, 0x723e4c, 0x961180, 4);
        Write(sky, 0x723e3c, 0x961180, 4);
        Write(course, 0x961180, static_cast<uint16_t>(-80), 2);
        Write(course, 0x961182, 80, 2);
        Write(course, 0x961184, 0x38fecc0f, 4);
        Write(course, 0x961188, 0x38e0e0e0, 4);
        for (const uint32_t operand : {0x722dfdu, 0x722e1eu, 0x722e3fu, 0x722e60u, 0x722e81u, 0x722ea2u, 0x722ec3u, 0x722ee4u})
            Write(loader, operand, 0x953cc0, 4);
        for (const uint32_t operand : {0x718ea2u, 0x718ea7u, 0x718eacu}) Write(clear, operand, 0x3f800000, 4);
        return ExeImage({setup, course_code, code, data, course, clear, loader, sky});
    }
}

BOOST_AUTO_TEST_CASE(SnowboardExeReadsTheTexturesOfTheModels){
    const SnowboardExe::Tables tables = SnowboardExe::ReadTables(SnowboardImage());
    BOOST_REQUIRE_EQUAL(tables.textures.size(), 2u);
    BOOST_CHECK_EQUAL(tables.textures[0].name, "ki0");
    BOOST_CHECK_EQUAL(tables.textures[0].bits, 4);
    BOOST_CHECK_EQUAL(tables.textures[0].x, 320);
    BOOST_CHECK_EQUAL(tables.textures[0].height, 64);
    BOOST_CHECK(!tables.textures[0].special);
    BOOST_CHECK_EQUAL(tables.textures[1].bits, 8);
    BOOST_CHECK(tables.textures[1].special);
    BOOST_CHECK(!SnowboardExe::IsKnownVersion(SnowboardImage()));
}

BOOST_AUTO_TEST_CASE(SnowboardExeReadsTheCourses){
    const SnowboardExe::Tables tables = SnowboardExe::ReadTables(SnowboardImage());
    BOOST_CHECK((tables.pole_points == std::vector<int>{7, 13}));
    BOOST_CHECK_EQUAL(tables.story.pole, 231);
    BOOST_CHECK_EQUAL(tables.gold_saucer.pole, 175);
    const SnowboardExe::Course& course = tables.story;
    BOOST_REQUIRE_EQUAL(course.blocks.size(), 1u);
    const SnowboardExe::Block& block = course.blocks[0];
    BOOST_CHECK_EQUAL(block.header[0], 3);
    BOOST_CHECK_EQUAL(block.points[1].x, 256);
    BOOST_CHECK_EQUAL(block.points[1].y, -5);
    BOOST_CHECK_EQUAL(block.points[1].z, 7);
    BOOST_CHECK_EQUAL(block.colours[0][0], 0xc0);
    BOOST_CHECK_EQUAL(block.colours[0][2], 0xe0);
    BOOST_CHECK_EQUAL(block.triangles[0][0], 8);
    BOOST_CHECK_EQUAL(block.triangles[0][1], 7);
    BOOST_CHECK_EQUAL(block.triangles[0][2], 0);
    BOOST_REQUIRE_EQUAL(course.tracks.size(), 1u);
    const SnowboardExe::Track& track = course.tracks[0];
    BOOST_CHECK_EQUAL(track.previous, -1);
    BOOST_REQUIRE_EQUAL(track.placements.size(), 2u);
    const SnowboardExe::Placement& second = track.placements[1];
    BOOST_CHECK_EQUAL(second.block, 0);
    BOOST_CHECK_EQUAL(second.flags, 9);
    BOOST_CHECK_EQUAL(second.scenery[0], 0x4b);
    BOOST_CHECK_EQUAL(second.scenery[1], 0x4c);
    BOOST_CHECK_EQUAL(second.scenery[2], 0);
    BOOST_CHECK_EQUAL(second.yaw, 113);
    BOOST_CHECK_EQUAL(second.position.x, -140);
    BOOST_CHECK_EQUAL(second.position.y, 1536);
    BOOST_CHECK_EQUAL(second.position.z, 0);
    const SnowboardExe::Sky& sky = tables.sky;
    BOOST_CHECK_EQUAL(sky.angle_shift, 2);
    BOOST_CHECK_EQUAL(sky.panorama_top, -64);
    BOOST_CHECK_EQUAL(sky.panorama_width, 1024);
    BOOST_CHECK_EQUAL(sky.strip_width, 64);
    BOOST_CHECK_EQUAL(sky.strip_height, 128);
    BOOST_CHECK_EQUAL(sky.band_offset, 96);
    BOOST_REQUIRE_EQUAL(sky.story_bands.size(), 1u);
    BOOST_CHECK(sky.gold_saucer_bands.empty());
    BOOST_CHECK_EQUAL(sky.story_bands[0].top, -80);
    BOOST_CHECK_EQUAL(sky.story_bands[0].height, 80);
    BOOST_CHECK_EQUAL(sky.story_bands[0].top_colour[0], 0x0f);
    BOOST_CHECK_EQUAL(sky.story_bands[0].top_colour[2], 0xfe);
    BOOST_CHECK_EQUAL(sky.story_bands[0].bottom_colour[1], 0xe0);
    BOOST_REQUIRE_EQUAL(sky.panorama.size(), 8u);
    BOOST_CHECK_EQUAL(sky.panorama[7], "ki0");
    BOOST_CHECK_EQUAL(sky.clear[1], 1.0f);
    const std::string lua = SnowboardExe::ToLua(tables);
    BOOST_CHECK(lua.find("panorama_top = -64") != std::string::npos);
    BOOST_CHECK(lua.find("pole_points = {7, 13}") != std::string::npos);
    BOOST_CHECK(lua.find("yaws = {0, 113}") != std::string::npos);
    BOOST_CHECK(lua.find("previous = -1, next = {0, 0}") != std::string::npos);
}
