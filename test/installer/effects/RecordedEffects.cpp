/*
 * Copyright (C) 2022 The V-Gears Team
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

#include <boost/test/unit_test.hpp>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include "installer/effects/MeshFile.h"
#include "installer/effects/RecordedEffects.h"
#include "installer/effects/SpriteFile.h"

namespace{

    void Add16(std::vector<uint8_t>& data, int value){
        data.push_back(value & 0xFF);
        data.push_back((value >> 8) & 0xFF);
    }

    /**
     * A sprite file with two frames: one quad of the page 0x2C, and one of the page 0x2D, mirrored.
     */
    std::vector<uint8_t> MakeSprite(){
        std::vector<uint8_t> data = {'#', ' ', 0, 0, 2, 0, 0, 0};
        const int quads[2][3] = {{0, 0x2C, 482}, {1, 0x2D, 483}};
        for (const auto& quad : quads){
            Add16(data, 0);
            Add16(data, 1);
            for (int value : {quad[0], 0, -32, -40, 64, 16, quad[1], quad[2] << 6, 63, 128}) Add16(data, value);
        }
        return data;
    }

    /**
     * A model with one textured triangle.
     */
    std::vector<uint8_t> MakeMesh(){
        std::vector<uint8_t> data(128, 0);
        const auto add32 = [&](uint32_t value){Add16(data, value & 0xFFFF); Add16(data, value >> 16);};
        const auto add_float = [&](float value){uint32_t bits; std::memcpy(&bits, &value, 4); add32(bits);};
        // Counts: vertices, texture coordinates, colours, polygons and groups.
        const std::pair<int, int> counts[] = {{3, 3}, {6, 3}, {7, 3}, {9, 1}, {13, 1}};
        for (const auto& c : counts) data[4 * c.first] = c.second;
        for (float v : {0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 2.f}) add_float(v);
        for (float v : {0.f, 0.f, 0.5f, 0.f, 0.f, 0.25f}) add_float(v);
        // Colours of the vertices (blue, green, red, alpha), and of the polygon.
        for (int i = 0; i < 4; i ++) add32(0xFFFF8000);
        for (int v : {0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0}) Add16(data, v);
        for (uint32_t v : {2, 0, 1, 0, 3, 0, 0, 0, 0, 0, 0, 0, 1, 0}) add32(v);
        return data;
    }

    class FakeAssets : public EffectAssets{
        public:
            std::vector<std::string> saved;
            std::vector<uint8_t> ReadFile(const std::string&, const std::string& name) override{
                if (name == "M.RSD"){
                    const std::string text = "@RSD940102\r\nPLY=M.PLY\r\nNTEX=1\r\nTEX[0]=A0.TIM\r\n";
                    return {text.begin(), text.end()};
                }
                if (name == "M.PLY") return MakeMesh();
                return MakeSprite();
            }
            Texture ReadTexture(const std::string&, const std::string&) override{return {256, 128, 4, 480};}
            std::string SaveImage(const std::string&, const std::string& name, unsigned int palette) override{
                saved.push_back(name + " " + std::to_string(palette));
                return "image" + std::to_string(saved.size());
            }
    };

    /**
     * An effect that draws the sprite with two textures, past its last frame.
     */
    Recording MakeRecording(){
        Recording recording;
        recording.ticks = 1;
        recording.resources = {{"MAGIC/A", {"A0.TIM", "A.SPT"}, 0}, {"MAGIC/A", {"A1.TIM"}, 0}, {"MAGIC/A", {"M.RSD"}, 25}};
        Recording::Sprite sprite{};
        sprite.pages = {0, 1};
        sprite.palette = -1;
        sprite.frame = 9;
        sprite.place = {{Recording::Place::Anchor::POINT, 3}, {Recording::Place::Anchor::POINT, 3}, 1, {}};
        sprite.depth = {0, -1};
        sprite.matrix[0] = {4096, 0};
        sprite.facing = true;
        sprite.colour = 0x2C804000;
        recording.sprites = {sprite};
        return recording;
    }
}

BOOST_AUTO_TEST_CASE(effect_sprite_file){
    const SpriteFile file(MakeSprite());
    BOOST_REQUIRE_EQUAL(file.GetFrames().size(), 2u);
    const SpriteFile::Quad& quad = file.GetFrames()[0].at(0);
    BOOST_CHECK_EQUAL(quad.x, -32);
    BOOST_CHECK_EQUAL(quad.y, -40);
    BOOST_CHECK_EQUAL(quad.u, 64);
    BOOST_CHECK_EQUAL(quad.v, 16);
    BOOST_CHECK_EQUAL(quad.w, 63);
    BOOST_CHECK_EQUAL(quad.h, 128);
    BOOST_CHECK_EQUAL(quad.clut >> 6, 482);
    BOOST_CHECK_EQUAL(file.GetPages().size(), 2u);
    std::vector<uint8_t> truncated = MakeSprite();
    truncated.pop_back();
    BOOST_CHECK_THROW(SpriteFile{truncated}, std::runtime_error);
    std::vector<uint8_t> endless = MakeSprite();
    endless[7] = 0xFF;
    BOOST_CHECK_THROW(SpriteFile{endless}, std::runtime_error);
    BOOST_CHECK_THROW(SpriteFile{std::vector<uint8_t>{}}, std::runtime_error);
}

BOOST_AUTO_TEST_CASE(effect_textures_and_palettes){
    FakeAssets assets;
    std::ostringstream out;
    RecordedEffects::WriteEffect(out, MakeRecording(), assets);
    // Each page uses its texture, with the palette of the quad.
    const std::vector<std::string> expected = {"A0.TIM 2", "A1.TIM 3"};
    BOOST_CHECK_EQUAL_COLLECTIONS(assets.saved.begin(), assets.saved.end(), expected.begin(), expected.end());
    const std::string text = out.str();
    BOOST_CHECK(text.find("image = 2, flip_x = true, flip_y = false, blend = 1") != std::string::npos);
    // The frame past the last one is the last one, and half brightness is full.
    BOOST_CHECK(text.find("animation = 1, frame = 2") != std::string::npos);
    BOOST_CHECK(text.find("colour = {0, 0.501960784, 1}") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(effect_missing_palette){
    FakeAssets assets;
    std::ostringstream out;
    Recording recording = MakeRecording();
    recording.sprites[0].palette = 4;
    RecordedEffects::WriteEffect(out, recording, assets);
    // The texture has 4 palettes: a fifth one is the first one.
    const std::vector<std::string> expected = {"A0.TIM 0", "A1.TIM 0"};
    BOOST_CHECK_EQUAL_COLLECTIONS(assets.saved.begin(), assets.saved.end(), expected.begin(), expected.end());
}

BOOST_AUTO_TEST_CASE(effect_summon){
    FakeAssets assets;
    Recording recording = MakeRecording();
    recording.sprites[0].place = {
      {Recording::Place::Anchor::CREATURE_BONE, 5}, {Recording::Place::Anchor::CREATURE_BONE, 5}, 1, {}
    };
    recording.sounds = {{4, {427, 428}}};
    recording.creature = {{14, {1, -2, 3}, 1024}};
    recording.knights = {{165, 0}};
    recording.camera = {{20, {1, 2, 3}, {4, 5, 6}, false, true}};
    std::ostringstream out;
    RecordedEffects::WriteEffect(out, recording, assets);
    const std::string text = out.str();
    BOOST_CHECK(text.find("tick = 0, bone = 5") != std::string::npos);
    BOOST_CHECK(text.find("{tick = 4, ids = {427, 428}}") != std::string::npos);
    BOOST_CHECK(text.find("{tick = 14, position = {1, -2, 3}, yaw = 1024}") != std::string::npos);
    BOOST_CHECK(text.find("{tick = 165, number = 1}") != std::string::npos);
    BOOST_CHECK(text.find("position = {1, 2, 3}, look = {4, 5, 6}, look_follows = true}") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(effect_model){
    FakeAssets assets;
    Recording recording = MakeRecording();
    recording.sprites.clear();
    Recording::Model model{};
    model.resource = 2;
    model.place = {{Recording::Place::Anchor::MODEL_POINT, 0}, {Recording::Place::Anchor::TARGET, 0}, 1, {}};
    model.matrix[0] = {0, 16};
    model.brightness = 128;
    model.page = 0x20;
    model.palette = -1;
    recording.models = {model, model};
    std::ostringstream out;
    RecordedEffects::WriteEffect(out, recording, assets);
    const std::string text = out.str();
    // The model is written once, with its size applied.
    BOOST_CHECK_EQUAL(assets.saved.size(), 1u);
    BOOST_CHECK(text.find("vertices = {0,0,0,0,0,1,0.501960784,0,25,0,0,0.5,0,") != std::string::npos);
    BOOST_CHECK(text.find("model_point = 1, on_ground = true, depth = 0, matrix = {0, ") != std::string::npos);
    BOOST_CHECK(text.find("matrix_extent = {16, ") != std::string::npos);
    BOOST_CHECK(text.find("brightness = 0.501960784, blend = 1") != std::string::npos);
    std::vector<uint8_t> truncated = MakeMesh();
    truncated.pop_back();
    BOOST_CHECK_THROW(MeshFile{truncated}, std::runtime_error);
}

BOOST_AUTO_TEST_CASE(effect_square){
    FakeAssets assets;
    Recording recording = MakeRecording();
    Recording::Sprite& sprite = recording.sprites[0];
    sprite.square = true;
    sprite.pages = {};
    sprite.frame = 0;
    // The palette row 481 of a texture whose first one is in the row 480.
    sprite.quad = {0, -16, -16, 32, 64, 0x3A, 481 << 6, 31, 15};
    std::ostringstream out;
    RecordedEffects::WriteEffect(out, recording, assets);
    const std::vector<std::string> expected = {"A0.TIM 1"};
    BOOST_CHECK_EQUAL_COLLECTIONS(assets.saved.begin(), assets.saved.end(), expected.begin(), expected.end());
    BOOST_CHECK(out.str().find("{{x = -16, y = -16, w = 31, h = 15, u = 32, v = 64, image = 1, flip_x = false, flip_y = false, blend = 1}}") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(effect_height_from_another_point){
    FakeAssets assets;
    Recording recording = MakeRecording();
    recording.sprites[0].place = {
      {Recording::Place::Anchor::POINT, 3}, {Recording::Place::Anchor::MODEL_POINT, 1}, 0.5, {}
    };
    std::ostringstream out;
    RecordedEffects::WriteEffect(out, recording, assets);
    BOOST_CHECK(out.str().find("point = 3, height_model_point = 2, height_weight = 0.5") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(effect_polygons){
    FakeAssets assets;
    Recording recording = MakeRecording();
    recording.sprites.clear();
    Recording::Polygon polygon{};
    polygon.corners = 3;
    polygon.texture = -1;
    polygon.blend = 1;
    polygon.offsets[1][0] = {10, 0};
    polygon.offsets[2][1] = {0, 0.5};
    polygon.colours[0] = {255, 0, 0};
    Recording::Polygon textured = polygon;
    textured.facing = true;
    textured.depth = {-64, 0};
    textured.texture = 0;
    textured.clut = 482 << 6;
    textured.uv[1] = {128, 64};
    textured.colours[0] = {128, 64, 0};
    recording.polygons = {polygon, textured};
    std::ostringstream out;
    RecordedEffects::WriteEffect(out, recording, assets);
    const std::string text = out.str();
    // Without texture the colours are as they are, with one half is full.
    BOOST_CHECK(text.find("corners = {0,0,0,10,0,0,0,0,0}, corners_extent = {0,0,0,0,0,0,0,0.5,0}, colours = {1,0,0,") != std::string::npos);
    BOOST_CHECK(text.find("facing = true, depth = -64") != std::string::npos);
    BOOST_CHECK(text.find("image = 1, uv = {0,0,0.5,0.5,0,0}, colours = {1,0.501960784,0,") != std::string::npos);
    const std::vector<std::string> expected = {"A0.TIM 2"};
    BOOST_CHECK_EQUAL_COLLECTIONS(assets.saved.begin(), assets.saved.end(), expected.begin(), expected.end());
}
