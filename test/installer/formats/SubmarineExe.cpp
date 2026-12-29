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

#include <map>
#include <stdexcept>
#include <cstring>
#include <boost/test/unit_test.hpp>
#include "installer/formats/SubmarineExe.h"

namespace{

    const uint32_t CODE = 0x768000;
    const uint32_t DATA = 0x970000;

    void Write(ExeImage::Section& section, const uint32_t address, const uint32_t value, const int size){
        for (int i = 0; i < size; ++ i) section.data[address - section.address + i] = value >> (8 * i) & 0xFF;
    }

    /** A map of digits, with the first one of each row changed to tell them apart. */
    void WriteMap(ExeImage::Section& data, const uint32_t address, const char first){
        for (uint32_t i = 0; i < 64 * 64; ++ i) data.data[address - data.address + i] = '0' + (i % 7);
        data.data[address - data.address] = first;
        data.data[address - data.address + 64 * 64] = 0;
    }

    /** An executable with the places of the tables, with made up numbers in them. */
    ExeImage MakeExe(){
        ExeImage::Section code{CODE, std::vector<uint8_t>(0x32000, 0)};
        ExeImage::Section data{DATA, std::vector<uint8_t>(0x40000, 0)};
        // The jump tables that lead to the code of each stage, where the operands are.
        uint32_t second_map = DATA + 0x2000;
        for (uint32_t stage = 0; stage < 6; ++ stage){
            const uint32_t setup = 0x77a000 + 0x10 * stage;
            const uint32_t points_code = 0x77b000 + 0x10 * stage;
            const uint32_t first_map = DATA + 0x20000 + 0x1004 * stage;
            Write(code, 0x7754bc + 4 * stage, setup, 4);
            Write(code, setup + 1, second_map, 4);
            Write(code, 0x784a1a + 4 * stage, points_code, 4);
            Write(code, points_code + 3, second_map + 0x1808, 4);
            Write(code, std::vector<uint32_t>{0x776f58, 0x779610, 0x77bcc8, 0x77d83a, 0x77ecf8, 0x7805fa}[stage] + 1, first_map, 4);
            WriteMap(data, second_map, '1');
            WriteMap(data, first_map, '2');
            // Two points, the second of them the last, and a parameter.
            Write(data, second_map + 0x1808, stage, 4);
            Write(data, second_map + 0x1808 + 4, 14, 4);
            Write(data, second_map + 0x1808 + 0x20 + 4, 5, 4);
            Write(data, second_map + 0x1808 + 0x20 + 0x14, 20480, 4);
            Write(data, second_map + 0x1008 + 8, 77 + stage, 4);
            second_map += 0x3000;
        }
        // The types, and the mesh of the mines: four vertices, two triangles.
        Write(code, 0x784733 + 2, DATA + 0x1000, 4);
        Write(data, DATA + 0x1000 + 0x20 + 4, 15, 4);
        Write(code, 0x790812 + 3, DATA + 0x800, 4);
        Write(code, 0x79081c + 3, DATA + 0x840, 4);
        Write(code, 0x7909a7 + 3, DATA + 0x860, 4);
        Write(code, 0x790960 + 6, 2, 1);
        const int16_t vertices[4][3] = {{-16, 0, 16}, {16, 0, 16}, {0, 32, 0}, {0, -32, 0}};
        for (uint32_t i = 0; i < 4; ++ i)
            for (uint32_t j = 0; j < 3; ++ j) Write(data, DATA + 0x800 + 8 * i + 2 * j, static_cast<uint16_t>(vertices[i][j]), 2);
        const uint8_t triangles[2][4] = {{3, 0, 1, 0}, {2, 1, 0, 0}};
        const uint8_t extra[2][4] = {{0xc0, 0xa0, 0x80, 0x7f}, {0x10, 0x20, 0x30, 0x7f}};
        for (uint32_t i = 0; i < 2; ++ i)
            for (uint32_t j = 0; j < 4; ++ j){
                Write(data, DATA + 0x840 + 4 * i + j, triangles[i][j], 1);
                Write(data, DATA + 0x860 + 4 * i + j, extra[i][j], 1);
            }
        // Two models of 3 points and 2 triangles (the count is 3), that share the points and the triangles.
        Write(code, 0x78ff30 + 1, DATA + 0x38000, 4);
        const int16_t points[3][3] = {{-5, 1, -12}, {0, 3, 9}, {4, -2, 7}};
        for (uint32_t i = 0; i < 3; ++ i)
            for (uint32_t j = 0; j < 3; ++ j) Write(data, DATA + 0x38100 + 8 * i + 2 * j, static_cast<uint16_t>(points[i][j]), 2);
        const uint8_t model_triangles[2][3] = {{0, 1, 2}, {2, 1, 0}};
        for (uint32_t i = 0; i < 2; ++ i)
            for (uint32_t j = 0; j < 3; ++ j) Write(data, DATA + 0x38118 + 4 * i + j, model_triangles[i][j], 1);
        for (uint32_t model = 0; model < 2; ++ model){
            Write(data, DATA + 0x38000 + 16 * model, DATA + 0x38100, 4);
            Write(data, DATA + 0x38000 + 16 * model + 4, DATA + 0x38118, 4);
            Write(data, DATA + 0x38000 + 16 * model + 8, DATA + 0x38200 + 0x40 * model, 4);
            Write(data, DATA + 0x38000 + 16 * model + 12, 3, 4);
            // The first colour of the first triangle tells the models apart.
            Write(data, DATA + 0x38200 + 0x40 * model, 0x010203 * (model + 1), 4);
            Write(data, DATA + 0x38200 + 0x40 * model + 4 * 4, 0x0a0b0c, 4);
        }
        // The ship: the speeds of the gears, four tables of the controls, the surface and some numbers of the code.
        Write(code, 0x78e7a8 + 3, DATA + 0x3a000, 4);
        for (uint32_t i = 0; i < 19; ++ i) Write(data, DATA + 0x3a000 + 4 * i, static_cast<uint32_t>(static_cast<int>(i) - 9), 4);
        const uint32_t response_instructions[4] = {0x78ee18, 0x78ee29, 0x78ee3b, 0x78ee4d};
        for (uint32_t table = 0; table < 4; ++ table){
            Write(code, response_instructions[table] + 4, DATA + 0x3a100 + 0x100 * table + 32, 4);
            for (uint32_t i = 0; i < 33; ++ i)
                Write(data, DATA + 0x3a100 + 0x100 * table + 2 * i, static_cast<uint16_t>((static_cast<int>(i) - 16) * 4 * (table + 1)), 2);
        }
        Write(code, 0x78f464 + 2, DATA + 0x3a800, 4);
        Write(data, DATA + 0x3a800, 5, 4);
        Write(code, 0x773bd2 + 1, DATA + 0x3a900, 4);
        Write(data, DATA + 0x3a900, static_cast<uint32_t>(-27), 4);
        Write(data, DATA + 0x3a900 + 4, 8, 4);
        Write(data, DATA + 0x3a900 + 8, static_cast<uint32_t>(-26), 4);
        Write(data, DATA + 0x3a900 + 0x10, 16384, 4);
        Write(data, DATA + 0x3a900 + 0x16, static_cast<uint16_t>(-5), 2);
        Write(data, DATA + 0x3a900 + 0x1c, 12288, 4);
        Write(data, DATA + 0x3a900 + 0x20, 1, 4);
        Write(data, DATA + 0x3a900 + 0x24, 2, 4);
        Write(code, 0x79008e + 2, 4, 1);
        Write(code, 0x795776 + 1, DATA + 0x3a980, 4);
        Write(data, DATA + 0x3a980, 8, 4);
        Write(code, 0x773c60 + 2, DATA + 0x3a9c0, 4);
        Write(data, DATA + 0x3a9c0, 36000, 4);
        // The cameras: the second one is the one that the record of the start asks for.
        Write(code, 0x78f19d + 2, DATA + 0x3ab00, 4);
        const uint32_t cameras[2][5] = {{1, 2, 3, 4, 5}, {16, 4, 512, 384, 12}};
        for (uint32_t camera = 0; camera < 2; ++ camera)
            for (uint32_t i = 0; i < 5; ++ i) Write(data, DATA + 0x3ab00 + 0x38 * camera + 4 * i, cameras[camera][i], 4);
        // The views: five records, 0x20 bytes before the numbers of the sonar of the first one.
        for (uint32_t view = 0; view < 5; ++ view){
            const uint32_t record = DATA + 0x3ab00 - 0x20 + 0x38 * view;
            Write(data, record, static_cast<uint32_t>(-100 * static_cast<int>(view + 1)), 4);
            Write(data, record + 4, 10 + view, 4);
            Write(data, record + 8, view, 4);
            Write(data, record + 0x10, 128 * (view + 1), 4);
            Write(data, record + 0x14, 100 + view, 4);
            Write(data, record + 0x18, view % 2, 4);
            Write(data, record + 0x1c, view == 2 ? 1 : 0, 4);
        }
        Write(code, 0x78f16a + 6, 256, 4);
        Write(code, 0x78ff41 + 2, 512, 4);
        Write(code, 0x78ffd7 + 3, 2048, 4);
        Write(code, 0x790009 + 3, 2049, 4);
        Write(code, 0x790045 + 6, 32, 4);
        Write(code, 0x775633 + 3, static_cast<uint32_t>(-512), 4);
        Write(code, 0x7756b3 + 3, 10240, 4);
        Write(code, 0x7756df + 3, 512, 4);
        Write(code, 0x775705 + 6, 16, 4);
        Write(code, 0x78ead7 + 3, static_cast<uint32_t>(-128), 4);
        Write(code, 0x78eb84 + 3, static_cast<uint32_t>(-256), 4);
        Write(code, 0x78ea47 + 3, 1008, 4);
        Write(code, 0x78e9de + 2, 4, 1);
        Write(code, 0x78ea20 + 2, 8, 1);
        Write(code, 0x78eb14 + 3, 4, 1);
        Write(code, 0x78ebc1 + 2, 8, 2);
        Write(code, 0x78eb4c + 3, 512, 4);
        Write(code, 0x776f09 + 7, 1651, 2);
        Write(code, 0x776f1b + 7, 1571, 2);
        Write(code, 0x776eff + 6, static_cast<uint32_t>(-128), 4);
        Write(code, 0x774b5d + 6, static_cast<uint32_t>(-16), 4);
        Write(code, 0x78f7c2 + 2, 6, 1);
        Write(code, 0x78940e + 2, 8, 1);
        Write(code, 0x774b56, 0x50, 1);
        Write(code, 0x78faae + 2, DATA + 0x3aa80, 4);
        Write(data, DATA + 0x3aa80, 96, 4);
        Write(code, 0x795279 + 2, DATA + 0x3aa84, 4);
        Write(data, DATA + 0x3aa84, 49152, 4);
        Write(code, 0x7952a8 + 2, DATA + 0x3aa88, 4);
        Write(data, DATA + 0x3aa88, 16384, 4);
        Write(code, 0x773c18 + 2, DATA + 0x3aa8c, 4);
        Write(data, DATA + 0x3aa8c, 350, 4);
        Write(code, 0x793427 + 2, DATA + 0x3aa90, 4);
        Write(data, DATA + 0x3aa90, 512, 4);
        Write(code, 0x78f7b6 + 3, 2048, 4);
        Write(code, 0x79343f + 2, 512, 4);
        Write(code, 0x798da0 + 2, 0x1ff000, 4);
        Write(code, 0x798df7 + 2, 21, 1);
        Write(code, 0x798dfa + 1, 192, 4);
        Write(code, 0x798e1c + 2, 4, 1);
        Write(code, 0x798e1f + 1, 128, 4);
        Write(code, 0x798d5f + 2, 32, 1);
        Write(code, 0x7963d6 + 2, 12, 1);
        Write(code, 0x796407 + 2, 24, 1);
        Write(code, 0x793971 + 2, 10, 1);
        Write(code, 0x784bef + 3, 0xffff0000, 4);
        Write(code, 0x784bf8 + 3, 0xffc0c000, 4);
        Write(code, 0x784c01 + 3, 0xff404000, 4);
        Write(code, 0x784c0a + 3, 0xff00ff00, 4);
        Write(code, 0x784c11 + 3, 0xffffffff, 4);
        Write(code, 0x784dae + 6, 1, 1);
        Write(code, 0x784dc1 + 6, 5, 1);
        Write(code, 0x784dca + 6, 8, 4);
        Write(code, 0x784dd4 + 1, 1, 4);
        Write(code, 0x784ddf + 2, 8, 1);
        Write(code, 0x785225 + 3, 1024, 4);
        Write(code, 0x790f90 + 2, 64, 1);
        Write(code, 0x79108b + 6, 0x447fc000, 4);
        Write(code, 0x7917f3 + 2, 0xff7f7f, 4);
        Write(code, 0x7917e6 + 2, 2, 1);
        Write(code, 0x7917e9 + 1, 255, 4);
        Write(code, 0x7908ff + 3, 0x7f, 1);
        Write(code, 0x77441b + 1, 405, 4);
        Write(code, 0x7956ee + 1, 466, 4);
        Write(code, 0x793401 + 1, 554, 4);
        Write(code, 0x793341 + 1, 553, 4);
        Write(code, 0x7755e8 + 1, 568, 4);
        Write(code, 0x775605 + 1, 560, 4);
        Write(code, 0x788ef0 + 1, 320, 4);
        Write(code, 0x789137 + 1, 320, 4);
        Write(code, 0x775576 + 1, 0x7e, 1);
        Write(code, 0x775593 + 1, 1, 1);
        Write(code, 0x774420 + 1, 0x40, 1);
        Write(code, 0x773b97 + 1, 70, 1);
        Write(code, 0x773bb3 + 1, 88, 1);
        Write(code, 0x774ba9 + 1, 300, 4);
        Write(code, 0x788e37 + 1, 579, 4);
        Write(code, 0x788e35 + 1, 0x40, 1);
        Write(code, 0x788c1f + 1, 0x20, 1);
        Write(code, 0x788cbe + 2, 0x2a, 1);
        Write(code, 0x788d60 + 2, 0x30, 1);
        Write(code, 0x788e02 + 1, 0x3a, 1);
        Write(code, 0x788e22 + 3, 0x7f, 1);
        Write(code, 0x7748c4 + 6, 0x10, 1);
        Write(code, 0x7748d9 + 1, 1, 1);
        Write(code, 0x7748db + 1, 0x1e, 1);
        Write(code, 0x7748ea + 6, 0x11, 1);
        Write(code, 0x774901 + 1, 0x58, 1);
        Write(code, 0x774935 + 1, 8, 1);
        Write(code, 0x784d9d + 2, DATA + 0x3aa98, 4);
        const float hundred = 100.0f;
        uint32_t hundred_bits;
        std::memcpy(&hundred_bits, &hundred, 4);
        Write(data, DATA + 0x3aa98, hundred_bits, 4);
        Write(code, 0x793241 + 2, DATA + 0x3aa94, 4);
        Write(data, DATA + 0x3aa94, 16, 4);
        Write(code, 0x783c8e + 2, DATA + 0x3aa9c, 4);
        Write(data, DATA + 0x3aa9c, 2560, 4);
        Write(code, 0x783d06 + 2, DATA + 0x3aaa0, 4);
        Write(data, DATA + 0x3aaa0, 2896, 4);
        for (uint32_t i = 0; i < 20; ++ i) Write(code, 0x782a33 + 10 * i + 6, 0x7f000000 + i, 4);
        Write(code, 0x78e782 + 3, 17, 1);
        Write(code, 0x78e92d + 3, 1008, 4);
        Write(code, 0x78eda7 + 3, 0xf0, 1);
        return ExeImage({code, data});
    }
}

BOOST_AUTO_TEST_CASE(SubmarineExeReadsTheStages){
    const SubmarineExe::Tables tables = SubmarineExe::ReadTables(MakeExe());
    BOOST_REQUIRE_EQUAL(tables.stages.size(), 6u);
    for (size_t stage = 0; stage < 6; ++ stage){
        const SubmarineExe::Stage& read = tables.stages[stage];
        BOOST_REQUIRE_EQUAL(read.map_a.size(), 64u);
        BOOST_CHECK_EQUAL(read.map_a[0].size(), 64u);
        BOOST_CHECK_EQUAL(read.map_a[0][0], '2');
        BOOST_CHECK_EQUAL(read.map_b[0][0], '1');
        // The empty entries at the end of the table are dropped.
        BOOST_REQUIRE_EQUAL(read.points.size(), 2u);
        BOOST_CHECK_EQUAL(read.points[0][0], static_cast<int32_t>(stage));
        BOOST_CHECK_EQUAL(read.points[0][1], 14);
        BOOST_CHECK_EQUAL(read.points[1][1], 5);
        BOOST_CHECK_EQUAL(read.points[1][5], 20480);
        BOOST_CHECK_EQUAL(read.parameters[2], 77 + static_cast<int32_t>(stage));
    }
    BOOST_REQUIRE_EQUAL(tables.types.size(), 128u);
    BOOST_CHECK_EQUAL(tables.types[1][1], 15);
}

BOOST_AUTO_TEST_CASE(SubmarineExeReadsTheMeshOfTheMines){
    const SubmarineExe::Mesh mesh = SubmarineExe::ReadTables(MakeExe()).mine;
    BOOST_REQUIRE_EQUAL(mesh.triangles.size(), 2u);
    BOOST_REQUIRE_EQUAL(mesh.vertices.size(), 4u);
    BOOST_CHECK_EQUAL(mesh.vertices[0][0], -16);
    BOOST_CHECK_EQUAL(mesh.vertices[3][1], -32);
    BOOST_CHECK_EQUAL(mesh.triangles[1][0], 2);
    BOOST_CHECK_EQUAL(mesh.extra[0][0], 0xc0);
    BOOST_CHECK_EQUAL(mesh.extra[1][3], 0x7f);
}

BOOST_AUTO_TEST_CASE(SubmarineExeReadsTheModels){
    const std::vector<SubmarineExe::Model> models = SubmarineExe::ReadTables(MakeExe()).models;
    // The third record has no triangles, so it is not a model.
    BOOST_REQUIRE_EQUAL(models.size(), 2u);
    for (const SubmarineExe::Model& model : models){
        BOOST_REQUIRE_EQUAL(model.vertices.size(), 3u);
        BOOST_REQUIRE_EQUAL(model.triangles.size(), 2u);
        BOOST_CHECK_EQUAL(model.vertices[0][2], -12);
        BOOST_CHECK_EQUAL(model.triangles[1][0], 2);
        BOOST_CHECK_EQUAL(model.colours[1][1][0], 0x0c);
    }
    // The colours are red, green, blue in the order of the bytes.
    BOOST_CHECK_EQUAL(models[0].colours[0][0][0], 3);
    BOOST_CHECK_EQUAL(models[0].colours[0][0][2], 1);
    BOOST_CHECK_EQUAL(models[1].colours[0][0][0], 6);
}

BOOST_AUTO_TEST_CASE(SubmarineExeReadsTheShip){
    const SubmarineExe::Ship ship = SubmarineExe::ReadTables(MakeExe()).ship;
    BOOST_REQUIRE_EQUAL(ship.speeds.size(), 19u);
    BOOST_CHECK_EQUAL(ship.speeds[0], -9);
    BOOST_CHECK_EQUAL(ship.speeds[18], 9);
    // The tables of the controls start at the control -16.
    for (size_t table = 0; table < 4; ++ table){
        BOOST_REQUIRE_EQUAL(ship.responses[table].size(), 33u);
        BOOST_CHECK_EQUAL(ship.responses[table][0], -64 * static_cast<int>(table + 1));
        BOOST_CHECK_EQUAL(ship.responses[table][16], 0);
    }
    std::map<std::string, int> constants(ship.constants.begin(), ship.constants.end());
    BOOST_CHECK_EQUAL(constants["gear_max"], 17);
    BOOST_CHECK_EQUAL(constants["pitch_limit"], 1008);
    // A number of one byte has its sign.
    BOOST_CHECK_EQUAL(constants["control_limit"], -16);
    BOOST_CHECK_EQUAL(constants["surface"], 5);
    // The record that sets the ship up, with its signs.
    BOOST_CHECK_EQUAL(constants["start_x"], -27);
    BOOST_CHECK_EQUAL(constants["start_depth"], 8);
    BOOST_CHECK_EQUAL(constants["start_z"], -26);
    BOOST_CHECK_EQUAL(constants["health"], 16384);
    BOOST_CHECK_EQUAL(constants["start_yaw"], -5);
    BOOST_CHECK_EQUAL(constants["speed_factor"], 12288);
    BOOST_CHECK_EQUAL(constants["camera"], 1);
    BOOST_CHECK_EQUAL(constants["model"], 2);
    BOOST_CHECK_EQUAL(constants["speed_shift"], 4);
    BOOST_CHECK_EQUAL(constants["floor_offset"], 8);
    BOOST_CHECK_EQUAL(constants["time_limit"], 36000);
    // The sonar and the launchers of the camera 1.
    BOOST_CHECK_EQUAL(constants["launcher_side"], 16);
    BOOST_CHECK_EQUAL(constants["launcher_up"], 4);
    BOOST_CHECK_EQUAL(constants["sonar_range"], 512);
    // The five views of the camera, and the numbers of its moves.
    BOOST_CHECK_EQUAL(constants["view0_pitch"], -100);
    BOOST_CHECK_EQUAL(constants["view4_pitch"], -500);
    BOOST_CHECK_EQUAL(constants["view3_yaw"], 13);
    BOOST_CHECK_EQUAL(constants["view2_distance"], 384);
    BOOST_CHECK_EQUAL(constants["view1_lens"], 101);
    BOOST_CHECK_EQUAL(constants["view1_tilts"], 1);
    BOOST_CHECK_EQUAL(constants["view2_lags"], 1);
    BOOST_CHECK_EQUAL(constants["view3_lags"], 0);
    BOOST_CHECK_EQUAL(constants["view_step"], 256);
    BOOST_CHECK_EQUAL(constants["intro_step"], 32);
    BOOST_CHECK_EQUAL(constants["end_pitch"], -512);
    BOOST_CHECK_EQUAL(constants["end_distance"], 10240);
    BOOST_CHECK_EQUAL(constants["lag_pitch_limit"], -128);
    BOOST_CHECK_EQUAL(constants["lag_yaw_return"], 8);
    // The shake of the screen.
    BOOST_CHECK_EQUAL(constants["shake_step_x"], 1651);
    BOOST_CHECK_EQUAL(constants["shake_step_y"], 1571);
    BOOST_CHECK_EQUAL(constants["shake_decay"], -128);
    BOOST_CHECK_EQUAL(constants["shake_end_decay"], -16);
    BOOST_CHECK_EQUAL(constants["shake_mine"], 6);
    BOOST_CHECK_EQUAL(constants["shake_shift"], 8);
    BOOST_CHECK_EQUAL(constants["shake_end"], 2);
    BOOST_CHECK_EQUAL(constants["sonar_window"], 384);
    BOOST_CHECK_EQUAL(constants["sonar_speed"], 12);
    BOOST_CHECK_EQUAL(constants["launcher_recharge"], 96);
    BOOST_CHECK_EQUAL(constants["mine_count"], 350);
    BOOST_CHECK_EQUAL(constants["shake"], 512);
    BOOST_CHECK_EQUAL(constants["mine_damage"], 2048);
    BOOST_CHECK_EQUAL(constants["hit_damage"], 512);
    BOOST_CHECK_EQUAL(constants["torpedo_speed"], 49152);
    BOOST_CHECK_EQUAL(constants["shot_speed"], 16384);
    BOOST_CHECK_EQUAL(constants["terrain_top"], 0x1ff000);
    BOOST_CHECK_EQUAL(constants["terrain_blue_step"], 21);
    BOOST_CHECK_EQUAL(constants["terrain_blue_base"], 192);
    BOOST_CHECK_EQUAL(constants["terrain_green_shift"], 4);
    BOOST_CHECK_EQUAL(constants["terrain_green_base"], 128);
    BOOST_CHECK_EQUAL(constants["terrain_centre"], 32);
    BOOST_CHECK_EQUAL(constants["terrain_window_back"], 12);
    BOOST_CHECK_EQUAL(constants["terrain_window"], 24);
    BOOST_CHECK_EQUAL(constants["trail_shift"], 10);
    BOOST_CHECK_EQUAL(constants["contact_red"], static_cast<int>(0xffff0000));
    BOOST_CHECK_EQUAL(constants["contact_white"], static_cast<int>(0xffffffff));
    BOOST_CHECK_EQUAL(constants["contact_least"], 1);
    BOOST_CHECK_EQUAL(constants["contact_greatest"], 5);
    BOOST_CHECK_EQUAL(constants["contact_far"], 8);
    BOOST_CHECK_EQUAL(constants["contact_base"], 1);
    BOOST_CHECK_EQUAL(constants["contact_add"], 8);
    BOOST_CHECK_EQUAL(constants["contact_pole"], 1024);
    BOOST_CHECK_EQUAL(constants["contact_divisor"], 100);
    BOOST_CHECK_EQUAL(constants["mine_column_top"], 64);
    BOOST_CHECK_EQUAL(static_cast<uint32_t>(constants["mine_column_bottom"]), 0x447fc000u);
    BOOST_CHECK_EQUAL(constants["mine_colour"], 0xff7f7f);
    BOOST_CHECK_EQUAL(constants["mine_fade_shift"], 2);
    BOOST_CHECK_EQUAL(constants["mine_fade_start"], 255);
    BOOST_CHECK_EQUAL(constants["mine_map_alpha"], 0x7f);
    BOOST_CHECK_EQUAL(constants["sound_sonar"], 405);
    BOOST_CHECK_EQUAL(constants["sound_launch"], 466);
    BOOST_CHECK_EQUAL(constants["sound_hit"], 554);
    BOOST_CHECK_EQUAL(constants["sound_mine"], 553);
    BOOST_CHECK_EQUAL(constants["sound_enemies"], 568);
    BOOST_CHECK_EQUAL(constants["sound_shots"], 560);
    BOOST_CHECK_EQUAL(constants["sound_near_shot"], 320);
    BOOST_CHECK_EQUAL(constants["sound_near_enemy"], 320);
    BOOST_CHECK_EQUAL(constants["sound_volume_effects"], 0x7e);
    BOOST_CHECK_EQUAL(constants["sound_volume_loops"], 1);
    BOOST_CHECK_EQUAL(constants["sound_pan_centre"], 0x40);
    BOOST_CHECK_EQUAL(constants["music_story"], 70);
    BOOST_CHECK_EQUAL(constants["music_arcade"], 88);
    BOOST_CHECK_EQUAL(constants["music_fade"], 300);
    BOOST_CHECK_EQUAL(constants["alarm_sound"], 579);
    BOOST_CHECK_EQUAL(constants["alarm_pan"], 0x40);
    BOOST_CHECK_EQUAL(constants["alarm_add_corner"], 0x20);
    BOOST_CHECK_EQUAL(constants["alarm_add_unused"], 0x2a);
    BOOST_CHECK_EQUAL(constants["alarm_add_first"], 0x30);
    BOOST_CHECK_EQUAL(constants["alarm_add_second"], 0x3a);
    BOOST_CHECK_EQUAL(constants["alarm_max"], 0x7f);
    BOOST_CHECK_EQUAL(constants["story_fade_second"], 16);
    BOOST_CHECK_EQUAL(constants["story_fade_volume"], 1);
    BOOST_CHECK_EQUAL(constants["story_fade_time"], 30);
    BOOST_CHECK_EQUAL(constants["story_music_second"], 17);
    BOOST_CHECK_EQUAL(constants["story_music"], 88);
    BOOST_CHECK_EQUAL(constants["story_follow_time"], 8);
    BOOST_CHECK_EQUAL(constants["trail_interval"], 16);
    BOOST_CHECK_EQUAL(constants["cone_front"], 2560);
    BOOST_CHECK_EQUAL(constants["cone_aim"], 2896);
    BOOST_CHECK_EQUAL(constants["trail_colour_0"], 0x7f000000);
    BOOST_CHECK_EQUAL(constants["trail_colour_19"], 0x7f000013);
}

BOOST_AUTO_TEST_CASE(SubmarineExeRefusesATriangleOutsideThePoints){
    ExeImage exe = MakeExe();
    ExeImage::Section data = exe.GetSections()[1];
    data.data[0x38118] = 9;
    BOOST_CHECK_THROW(SubmarineExe::ReadTables(ExeImage({exe.GetSections()[0], data})), std::runtime_error);
}

BOOST_AUTO_TEST_CASE(SubmarineExeRefusesAnUnknownVersion){
    BOOST_CHECK(!SubmarineExe::IsKnownVersion(MakeExe()));
    BOOST_CHECK_THROW(SubmarineExe::Read(MakeExe()), std::runtime_error);
}

BOOST_AUTO_TEST_CASE(SubmarineExeRefusesWrongMaps){
    ExeImage exe = MakeExe();
    // A map with something that is not a digit is not a map.
    ExeImage::Section broken = exe.GetSections()[1];
    broken.data[0x2000] = 'x';
    BOOST_CHECK_THROW(SubmarineExe::ReadTables(ExeImage({exe.GetSections()[0], broken})), std::runtime_error);
}

BOOST_AUTO_TEST_CASE(SubmarineExeWritesTheLua){
    const std::string lua = SubmarineExe::ToLua(SubmarineExe::ReadTables(MakeExe()));
    BOOST_CHECK(lua.find("SubmarineData = {") != std::string::npos);
    BOOST_CHECK(lua.find("map_a = {") != std::string::npos);
    BOOST_CHECK(lua.find("mine = {") != std::string::npos);
    BOOST_CHECK(lua.find("{-16, 0, 16},") != std::string::npos);
    BOOST_CHECK(lua.find("models = {") != std::string::npos);
    BOOST_CHECK(lua.find("{-5, 1, -12},") != std::string::npos);
    BOOST_CHECK(lua.find("gear_max = 17,") != std::string::npos);
}
