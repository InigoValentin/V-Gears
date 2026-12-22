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
#include <boost/test/unit_test.hpp>
#include "installer/formats/ChocoboExe.h"

namespace{

    void Put32(std::vector<uint8_t>& data, const size_t at, const uint32_t value){
        for (int i = 0; i < 4; ++ i) data[at + i] = static_cast<uint8_t>(value >> (8 * i));
    }

    void Put16(std::vector<uint8_t>& data, const size_t at, const int value){
        data[at] = static_cast<uint8_t>(value & 0xff);
        data[at + 1] = static_cast<uint8_t>(value >> 8);
    }

    ExeImage MakeExe(const bool right_code){
        ExeImage::Section code{0x7684f0, std::vector<uint8_t>(0x1200, 0)};
        // mov eax, 0x3de at 0x7684f9, mov eax, 0x320 at 0x768500.
        code.data[9] = right_code ? 0xb8 : 0x90;
        Put32(code.data, 10, 0x3de);
        code.data[0x10] = 0xb8;
        Put32(code.data, 0x11, 0x320);
        ExeImage::Section data{0x962800, std::vector<uint8_t>(0xc000, 0)};
        const std::string names[] = {"CD.hrc", "DB.anm", "DC.anm", "DH.hrc", "DV.anm", "EA.hrc"};
        size_t at = 8;
        for (const std::string& name : names){
            std::memcpy(&data.data[at], name.c_str(), name.size() + 1);
            at += 8;
        }
        const char* path = "C:\\FF7\\chocobo\\ch_chr.cpp";
        std::memcpy(&data.data[at], path, std::strlen(path) + 1);
        // The classes, at 0x96baa0.
        const int classes[4][4] = {{2500, 500, 1700, 200}, {3000, 600, 2200, 300}, {3500, 700, 3000, 500}, {5000, 800, 4000, 500}};
        for (int c = 0; c < 4; ++ c) for (int i = 0; i < 4; ++ i) Put16(data.data, 0x96baa0 - 0x962800 + c * 8 + i * 2, classes[c][i]);
        // The switch of the tints: the jump table at 0x769627 and the cases at 0x769400 + 0x20 * type, each with
        // mov BYTE PTR [reg+6], red; [reg+7], green; [reg+8], blue.
        const int tints[4][3] = {{0, 0, 0}, {64, 64, 0}, {64, 16, 0}, {0, 16, 64}};
        for (int t = 0; t < 4; ++ t){
            const size_t case_at = 0x769400 + 0x20 * t - 0x7684f0;
            Put32(code.data, 0x769627 - 0x7684f0 + t * 4, static_cast<uint32_t>(0x769400 + 0x20 * t));
            for (int c = 0; c < 3; ++ c){
                code.data[case_at + c * 4] = 0xc6;
                code.data[case_at + c * 4 + 1] = static_cast<uint8_t>(0x40 + c);
                code.data[case_at + c * 4 + 2] = static_cast<uint8_t>(6 + c);
                code.data[case_at + c * 4 + 3] = static_cast<uint8_t>(tints[t][c]);
            }
        }
        // The divisor of the tints, 256.0f.
        ExeImage::Section constants{0x7ade08, std::vector<uint8_t>(8, 0)};
        Put32(constants.data, 0, 0x43800000);
        // The board of prizes: the table of each class is picked by mov DWORD PTR ds:0xe651e0, table at the
        // address of the jump table of 0x76df94.
        ExeImage::Section board_code{0x76d492, std::vector<uint8_t>(0xb20, 0)};
        const uint32_t tables[4] = {0x96e068, 0x96e028, 0x96dfd0, 0x96df70};
        for (int c = 0; c < 4; ++ c){
            const uint32_t at = 0x76d492 + 0x10 * c;
            Put32(board_code.data, 0x76df94 - 0x76d492 + c * 4, at);
            Put32(board_code.data, at - 0x76d492, 0x51e005c7);
            Put32(board_code.data, at - 0x76d492 + 6, tables[c]);
            // The table: the count and the entries (prize, late, amount, special).
            Put32(data.data, tables[c] - 0x962800, 3 + c);
            for (int e = 0; e < 3 + c; ++ e) Put32(data.data, tables[c] - 0x962800 + 4 + e * 4,
              static_cast<uint32_t>(10 * c + e) | (e == 1 ? 0x100u : 0u) | (5u << 16) | (e == 2 ? 0x1000000u : 0u));
        }
        // The pairs, in the order of the racers, the cells in the board and the numbers of the prizes.
        int pair = 0;
        for (int a = 0; a < 6; ++ a) for (int b = a + 1; b < 6; ++ b){
            const size_t at = 0x96cb30 - 0x962800 + pair * 8;
            Put16(data.data, at, a);
            Put16(data.data, at + 2, b);
            Put16(data.data, at + 4, pair % 5);
            Put16(data.data, at + 6, pair / 5);
            ++ pair;
        }
        for (int i = 0; i < 24; ++ i) Put32(data.data, 0x96d220 - 0x962800 + i * 4, static_cast<uint32_t>(100 + i));
        for (int c = 0; c < 4; ++ c) for (int k = 0; k < 4; ++ k) Put32(data.data, 0x96bb00 - 0x962800 + c * 16 + k * 4, 100 * c * k);
        // The names of the racers: 45 of 7 bytes, the letters are the ASCII code less 0x20.
        for (int i = 0; i < 45; ++ i){
            const std::string name = "Racer" + std::to_string(i % 10);
            for (size_t k = 0; k < name.size(); ++ k) data.data[0x96e318 - 0x962800 + i * 7 + k] = static_cast<uint8_t>(name[k] - 0x20);
        }
        // The progress that the late prizes need: cmp eax, 1000.
        ExeImage::Section progress{0x761b16, std::vector<uint8_t>(8, 0)};
        progress.data[0] = 0x3d;
        Put32(progress.data, 1, 1000);
        return ExeImage({code, data, constants, board_code, progress});
    }
}

BOOST_AUTO_TEST_CASE(ChocoboExeReadsTheClassesTheSprintGuidesAndTheModels){
    const ChocoboExe::Tables tables = ChocoboExe::Read(MakeExe(true));
    BOOST_REQUIRE(tables.valid);
    BOOST_CHECK_EQUAL(tables.sprint_guide[0], 0x3de);
    BOOST_CHECK_EQUAL(tables.sprint_guide[1], 0x320);
    BOOST_REQUIRE_EQUAL(tables.classes.size(), 4u);
    BOOST_CHECK_EQUAL(tables.classes[2].dash_base, 3500);
    BOOST_CHECK_EQUAL(tables.classes[2].run_range, 500);
    BOOST_REQUIRE_EQUAL(tables.models.size(), 3u);
    BOOST_CHECK_EQUAL(tables.models[0].name, "cd");
    BOOST_REQUIRE_EQUAL(tables.models[0].animations.size(), 2u);
    BOOST_CHECK_EQUAL(tables.models[0].animations[1], "dc");
    BOOST_CHECK_EQUAL(tables.models[2].name, "ea");
    BOOST_REQUIRE_EQUAL(tables.tints.size(), 4u);
    BOOST_CHECK_EQUAL(tables.tints[1].red, 64);
    BOOST_CHECK_EQUAL(tables.tints[2].green, 16);
    BOOST_CHECK_EQUAL(tables.tints[3].blue, 64);
    BOOST_CHECK_EQUAL(tables.tint_divisor, 256.0f);
    const ChocoboExe::Board& board = tables.board;
    BOOST_REQUIRE_EQUAL(board.prize_tables.size(), 4u);
    // The first class has the last table of the code.
    BOOST_CHECK_EQUAL(board.prize_tables[0].size(), 3u);
    BOOST_CHECK_EQUAL(board.prize_tables[3].size(), 6u);
    BOOST_CHECK_EQUAL(board.prize_tables[3][1].id, 31);
    BOOST_CHECK(board.prize_tables[3][1].late);
    BOOST_CHECK(board.prize_tables[3][2].special);
    BOOST_CHECK(!board.prize_tables[3][0].special);
    BOOST_CHECK_EQUAL(board.prize_tables[3][0].amount, 5);
    BOOST_REQUIRE_EQUAL(board.pair_cells.size(), 15u);
    BOOST_CHECK_EQUAL(board.pair_cells[6].first, 1);
    BOOST_CHECK_EQUAL(board.pair_cells[6].second, 3);
    BOOST_REQUIRE_EQUAL(board.names.size(), 45u);
    BOOST_CHECK_EQUAL(board.names[13], "Racer3");
    BOOST_CHECK_EQUAL(board.pair_cells[14].column, 2);
    BOOST_REQUIRE_EQUAL(board.prize_numbers.size(), 24u);
    BOOST_CHECK_EQUAL(board.prize_numbers[5], 105);
    BOOST_CHECK_EQUAL(board.costs[2][3], 600);
    BOOST_CHECK_EQUAL(board.late_progress, 1000);
}

BOOST_AUTO_TEST_CASE(ChocoboExeIsNotValidForAnotherVersion){
    BOOST_CHECK(!ChocoboExe::Read(MakeExe(false)).valid);
}
