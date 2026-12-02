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
#include "installer/formats/BattleSceneReader.h"

namespace{

    typedef std::vector<u8> Bytes;

    // Where each part of a scene starts, from the sizes of the parts before it.
    const size_t SETUPS = 8;
    const size_t CAMERAS = SETUPS + 4 * 20;
    const size_t FORMATIONS = CAMERAS + 4 * 48;
    const size_t ENEMIES = FORMATIONS + 4 * 6 * 16;
    const size_t ATTACKS = ENEMIES + 3 * 184;
    const size_t ATTACK_IDS = ATTACKS + 32 * 28;
    const size_t ATTACK_NAMES = ATTACK_IDS + 64;
    const size_t AI = 0x0E80;

    void Put16(Bytes& b, size_t at, unsigned value){b[at] = value & 0xFF; b[at + 1] = (value >> 8) & 0xFF;}

    void Put32(Bytes& b, size_t at, unsigned value){Put16(b, at, value & 0xFFFF); Put16(b, at + 2, value >> 16);}

    // A scene of the size that the AI scripts need, filled with zeros.
    Bytes Scene(size_t size = AI + 0x200){return Bytes(size, 0);}

    BattleSceneData Read(const Bytes& bytes){
        // File doesn't take a null pointer, which is what an empty vector gives.
        static const u8 nothing = 0;
        return BattleSceneReader::Read(File(bytes.empty() ? &nothing : bytes.data(), 0, static_cast<u32>(bytes.size())));
    }

}

BOOST_AUTO_TEST_CASE(TestBattleSceneReaderLayoutEndsWhereTheAiStarts){
    // The names end before the AI scripts, with room for padding.
    BOOST_CHECK(ATTACK_NAMES + 32 * 32 <= AI);
}

BOOST_AUTO_TEST_CASE(TestBattleSceneReaderHeaderAndSetups){
    Bytes b = Scene();
    Put16(b, 0, 101); Put16(b, 2, 102); Put16(b, 4, 103); Put16(b, 6, 9);
    const size_t setup = SETUPS + 20;       // The second one.
    Put16(b, setup, 0x11); Put16(b, setup + 2, 0x22); Put16(b, setup + 4, 0x33); Put16(b, setup + 6, 0x44);
    for (int i = 0; i < 4; ++ i) Put16(b, setup + 8 + 2 * i, 500 + i);
    Put16(b, setup + 16, 0x55);
    b[setup + 18] = 7; b[setup + 19] = 8;
    const BattleSceneData data = Read(b);
    BOOST_CHECK_EQUAL(data.enemy[0], 101);
    BOOST_CHECK_EQUAL(data.enemy[2], 103);
    BOOST_CHECK_EQUAL(data.unused, 9);
    BOOST_CHECK_EQUAL(data.setup[1].location, 0x11);
    BOOST_CHECK_EQUAL(data.setup[1].next_battle, 0x22);
    BOOST_CHECK_EQUAL(data.setup[1].escape_counter, 0x33);
    BOOST_CHECK_EQUAL(data.setup[1].next_arena_candidates[3], 503);
    BOOST_CHECK_EQUAL(data.setup[1].flags, 0x55);
    BOOST_CHECK_EQUAL(data.setup[1].layout, 7);
    BOOST_CHECK_EQUAL(data.setup[1].camera, 8);
    BOOST_CHECK_EQUAL(data.setup[0].location, 0);
}

BOOST_AUTO_TEST_CASE(TestBattleSceneReaderCamerasAreSigned){
    Bytes b = Scene();
    const size_t camera = CAMERAS + 2 * 48 + 12;     // The second position of the third camera.
    Put16(b, camera, 0xFFFF);                          // -1
    Put16(b, camera + 2, 1000);
    Put16(b, camera + 10, 0x8000);                     // -32768
    b[CAMERAS + 2 * 48 + 36 + 5] = 77;
    const BattleSceneData data = Read(b);
    BOOST_CHECK_EQUAL(data.camera[2].camera[1].x, -1);
    BOOST_CHECK_EQUAL(data.camera[2].camera[1].y, 1000);
    BOOST_CHECK_EQUAL(data.camera[2].camera[1].d_z, -32768);
    BOOST_CHECK_EQUAL(data.camera[2].unused[5], 77);
}

BOOST_AUTO_TEST_CASE(TestBattleSceneReaderFormationCoordinates){
    // The coordinates are 16 bit values 255 times bigger than the real ones, and the ones over 0x7F9B are negative.
    // Y and Z are swapped in the file.
    Bytes b = Scene();
    const size_t enemy = FORMATIONS + 16 * 7;        // The second enemy of the second formation.
    Put16(b, enemy, 300);
    Put16(b, enemy + 2, 255 * 10);
    Put16(b, enemy + 4, 255 * 20);
    Put16(b, enemy + 6, 0xFFFF - 255 * 5);
    Put16(b, enemy + 8, 1); Put16(b, enemy + 10, 2); Put32(b, enemy + 12, 0x01020304);
    const BattleSceneData data = Read(b);
    const auto& e = data.formation[1][1];
    BOOST_CHECK_EQUAL(e.id, 300);
    BOOST_CHECK_EQUAL(e.x, 10);
    BOOST_CHECK_EQUAL(e.z, 20);
    BOOST_CHECK_EQUAL(e.y, -5);
    BOOST_CHECK_EQUAL(e.row, 1);
    BOOST_CHECK_EQUAL(e.cover_flags, 2);
    BOOST_CHECK_EQUAL(e.flags, 0x01020304u);
}

BOOST_AUTO_TEST_CASE(TestBattleSceneReaderCoordinateLimits){
    // 0x7F9B is the last positive value, 0x7F9C the first negative one.
    Bytes b = Scene();
    Put16(b, FORMATIONS + 2, 0x7F9B);
    Put16(b, FORMATIONS + 4, 0x7F9C);
    const BattleSceneData data = Read(b);
    BOOST_CHECK_EQUAL(data.formation[0][0].x, 0x7F9B / 255);
    BOOST_CHECK_EQUAL(data.formation[0][0].z, (0x7F9C - 0xFFFF) / 255);
}

BOOST_AUTO_TEST_CASE(TestBattleSceneReaderEnemies){
    Bytes b = Scene();
    const size_t enemy = ENEMIES + 184;               // The second one.
    for (int i = 0; i < 5; ++ i) b[enemy + i] = 'A' + i;
    b[enemy + 32] = 50;                                 // Level.
    b[enemy + 39] = 9;                                  // Magic defense.
    b[enemy + 40 + 3] = 4;                              // Element 3.
    b[enemy + 48 + 3] = 5;                              // Rate of element 3.
    Put16(b, enemy + 72 + 2 * 15, 777);                 // Attack 15.
    Put16(b, enemy + 168, 400);                         // MP.
    Put32(b, enemy + 176 - 0, 0);
    const BattleSceneData data = Read(b);
    BOOST_CHECK_EQUAL(data.enemy_data[1].name[0], 'A');
    BOOST_CHECK_EQUAL(data.enemy_data[1].name[4], 'E');
    BOOST_CHECK_EQUAL(data.enemy_data[1].level, 50);
    BOOST_CHECK_EQUAL(data.enemy_data[1].mdef, 9);
    BOOST_CHECK_EQUAL(data.enemy_data[1].elements[3], 4);
    BOOST_CHECK_EQUAL(data.enemy_data[1].element_rates[3], 5);
    BOOST_CHECK_EQUAL(data.enemy_data[1].attacks[15], 777);
    BOOST_CHECK_EQUAL(data.enemy_data[0].level, 0);
}

BOOST_AUTO_TEST_CASE(TestBattleSceneReaderEnemyHpExpMoneyAreAtTheEnd){
    Bytes b = Scene();
    const size_t end = ENEMIES + 184;                    // The end of the first enemy.
    Put32(b, end - 20, 123456);                          // HP.
    Put32(b, end - 16, 2000);                            // Exp.
    Put32(b, end - 12, 300);                             // Money.
    Put32(b, end - 8, 0xAABBCCDD);                       // Immunities.
    const BattleSceneData data = Read(b);
    BOOST_CHECK_EQUAL(data.enemy_data[0].hp, 123456u);
    BOOST_CHECK_EQUAL(data.enemy_data[0].exp, 2000u);
    BOOST_CHECK_EQUAL(data.enemy_data[0].money, 300u);
    BOOST_CHECK_EQUAL(data.enemy_data[0].immunities, 0xAABBCCDDu);
}

BOOST_AUTO_TEST_CASE(TestBattleSceneReaderAttacks){
    Bytes b = Scene();
    const size_t attack = ATTACKS + 28 * 3;
    b[attack] = 200;                                     // Accuracy.
    Put16(b, attack + 4, 30);                            // MP.
    b[attack + 15] = 40;                                 // Power.
    Put32(b, attack + 20, 0x0000FF00);                   // Status.
    Put16(b, ATTACK_IDS + 2 * 3, 4321);
    for (int i = 0; i < 4; ++ i) b[ATTACK_NAMES + 32 * 3 + i] = 'F' + i;
    const BattleSceneData data = Read(b);
    BOOST_CHECK_EQUAL(data.attack_data[3].accuracy, 200);
    BOOST_CHECK_EQUAL(data.attack_data[3].mp, 30);
    BOOST_CHECK_EQUAL(data.attack_data[3].power, 40);
    BOOST_CHECK_EQUAL(data.attack_data[3].status, 0xFF00u);
    BOOST_CHECK_EQUAL(data.attack_ids[3], 4321);
    BOOST_CHECK_EQUAL(data.attack_names[3][0], 'F');
    BOOST_CHECK_EQUAL(data.attack_names[3][3], 'I');
}

BOOST_AUTO_TEST_CASE(TestBattleSceneReaderAiScripts){
    // The block has an offset for each of the 3 enemies, from the start of the block: 0xFFFF if it has no scripts.
    // An enemy has 16 offsets (0xFFFF for no script) and then the scripts, that end with the padding 0xFF.
    Bytes b = Scene();
    Put16(b, AI, 6);
    Put16(b, AI + 2, 0xFFFF);
    Put16(b, AI + 4, 54);
    const size_t first = AI + 6;
    for (int k = 0; k < 16; ++ k) Put16(b, first + 2 * k, 0xFFFF);
    Put16(b, first + 0, 32);
    Put16(b, first + 2 * 3, 40);
    const u8 s0[] = {1, 2, 0x73, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    for (int i = 0; i < 8; ++ i) b[first + 32 + i] = s0[i];
    const u8 s3[] = {0x73, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    for (int i = 0; i < 8; ++ i) b[first + 40 + i] = s3[i];
    const size_t third = AI + 54;
    for (int k = 0; k < 16; ++ k) Put16(b, third + 2 * k, 0xFFFF);
    Put16(b, third + 2 * 15, 32);
    b[third + 32] = 9; b[third + 33] = 0x73;
    const BattleSceneData data = Read(b);
    BOOST_REQUIRE_EQUAL(data.ai_scripts[0].size(), 16u);
    BOOST_CHECK((data.ai_scripts[0][0] == std::vector<u8>{1, 2, 0x73}));
    BOOST_CHECK((data.ai_scripts[0][3] == std::vector<u8>{0x73}));
    BOOST_CHECK(data.ai_scripts[0][1].empty());
    // The second enemy has none, and the third has its script in the last slot.
    for (const auto& script : data.ai_scripts[1]) BOOST_CHECK(script.empty());
    BOOST_REQUIRE_EQUAL(data.ai_scripts[2].size(), 16u);
    BOOST_CHECK(data.ai_scripts[2][15].size() >= 2u);
    BOOST_CHECK_EQUAL(data.ai_scripts[2][15][0], 9);
}

BOOST_AUTO_TEST_CASE(TestBattleSceneReaderWithoutAiBlockHasEmptyScripts){
    const BattleSceneData data = Read(Scene(AI));
    for (int e = 0; e < 3; ++ e){
        BOOST_REQUIRE_EQUAL(data.ai_scripts[e].size(), 16u);
        for (const auto& script : data.ai_scripts[e]) BOOST_CHECK(script.empty());
    }
}

BOOST_AUTO_TEST_CASE(TestBattleSceneReaderAiOffsetsOutsideTheSceneAreIgnored){
    Bytes b = Scene();
    Put16(b, AI, 0xFFF0);
    Put16(b, AI + 2, 6);
    Put16(b, AI + 4, 0xFFFF);
    // The second enemy has offsets of scripts that are out of its block.
    for (int k = 0; k < 16; ++ k) Put16(b, AI + 6 + 2 * k, 0x7000);
    const BattleSceneData data = Read(b);
    for (const auto& script : data.ai_scripts[0]) BOOST_CHECK(script.empty());
    for (const auto& script : data.ai_scripts[1]) BOOST_CHECK(script.empty());
}

BOOST_AUTO_TEST_CASE(TestBattleSceneReaderTruncatedFilesDoNotCrash){
    // Every length gives a scene, with zeros for what is missing.
    Bytes full = Scene();
    Put16(full, AI, 6);
    for (int k = 0; k < 16; ++ k) Put16(full, AI + 6 + 2 * k, k == 0 ? 32 : 0xFFFF);
    full[AI + 6 + 32] = 5; full[AI + 6 + 33] = 0x73;
    for (size_t length = 0; length <= full.size(); length += 17){
        const BattleSceneData data = Read(Bytes(full.begin(), full.begin() + length));
        BOOST_CHECK_EQUAL(data.ai_scripts[0].size(), 16u);
    }
    BOOST_CHECK_EQUAL(Read(Bytes()).enemy[0], 0);
}

BOOST_AUTO_TEST_CASE(TestBattleSceneReaderReadAiScriptsDirectly){
    Bytes b = Scene();
    Put16(b, AI, 6);
    Put16(b, AI + 2, 0xFFFF);
    Put16(b, AI + 4, 0xFFFF);
    for (int k = 0; k < 16; ++ k) Put16(b, AI + 6 + 2 * k, 0xFFFF);
    Put16(b, AI + 6, 32);
    b[AI + 6 + 32] = 1; b[AI + 6 + 33] = 0x73;
    BattleSceneData data{};
    BattleSceneReader::ReadAiScripts(b, data);
    BOOST_REQUIRE(!data.ai_scripts[0][0].empty());
    BOOST_CHECK_EQUAL(data.ai_scripts[0][0][0], 1);
}

BOOST_AUTO_TEST_CASE(TestBattleSceneReaderAiBlocksInAnyOrderDoNotCrash){
    // The second enemy's block starts before the first one's: the first one would have a negative size.
    Bytes b = Scene();
    Put16(b, AI, 100);
    Put16(b, AI + 2, 6);
    Put16(b, AI + 4, 0xFFFF);
    for (int k = 0; k < 16; ++ k) Put16(b, AI + 100 + 2 * k, 32);
    BattleSceneData data{};
    BattleSceneReader::ReadAiScripts(b, data);
    for (const auto& script : data.ai_scripts[0]) BOOST_CHECK(script.empty());
}
