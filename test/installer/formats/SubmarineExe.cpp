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

#include <stdexcept>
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
        ExeImage::Section code{CODE, std::vector<uint8_t>(0x30000, 0)};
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
}
