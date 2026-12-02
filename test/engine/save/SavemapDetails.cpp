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

#include <boost/filesystem.hpp>
#include <boost/test/unit_test.hpp>
#include <fstream>
#include <memory>
#include "TestLog.h"
#include "engine/save/Savemap.h"
#include "engine/save/SavemapHandler.h"

namespace{

    std::unique_ptr<Savemap> WriteAndRead(Savemap& savemap){
        TestLog::Ensure();
        const boost::filesystem::path file = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path();
        savemap.Write(1, file.string());
        auto read = std::make_unique<Savemap>();
        read->Read(file.string());
        boost::filesystem::remove(file);
        return read;
    }

    // A folder where the saved games of a handler are written, as the current one.
    struct SaveFolder{
        boost::filesystem::path previous = boost::filesystem::current_path();
        boost::filesystem::path folder = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path();
        SaveFolder(){
            TestLog::Ensure();
            boost::filesystem::create_directories(folder);
            boost::filesystem::current_path(folder);
        }
        ~SaveFolder(){
            boost::filesystem::current_path(previous);
            boost::filesystem::remove_all(folder);
        }
    };

}

BOOST_AUTO_TEST_CASE(TestSavemapWindowColoursKeepEveryCornerAndChannel){
    auto savemap = std::make_unique<Savemap>();
    savemap->SetWindowColours(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12);
    const auto read = WriteAndRead(*savemap);
    unsigned int expected = 1;
    for (unsigned int corner = 0; corner < 4; ++ corner){
        for (unsigned int component = 0; component < 3; ++ component){
            BOOST_CHECK_EQUAL(read->GetWindowCornerColourComponent(corner, component), expected);
            ++ expected;
        }
    }
}

BOOST_AUTO_TEST_CASE(TestSavemapLocation){
    auto savemap = std::make_unique<Savemap>();
    savemap->SetLocation(1.5f, -2.25f, 30.0f, 42, -90, "nrthmk", "North Corel");
    const auto read = WriteAndRead(*savemap);
    BOOST_CHECK_CLOSE(read->GetLocationX(), 1.5f, 0.001);
    BOOST_CHECK_CLOSE(read->GetLocationY(), -2.25f, 0.001);
    BOOST_CHECK_CLOSE(read->GetLocationZ(), 30.0f, 0.001);
    BOOST_CHECK_EQUAL(read->GetLocationTriangle(), 42u);
    BOOST_CHECK_EQUAL(read->GetLocationAngle(), -90);
    BOOST_CHECK_EQUAL(read->GetLocationField(), "nrthmk");
    BOOST_CHECK_EQUAL(read->GetLocationName(), "North Corel");
}

BOOST_AUTO_TEST_CASE(TestSavemapCharacterInformation){
    auto savemap = std::make_unique<Savemap>();
    savemap->SetCharacterInfo(2, 2, "Tifa", true, true, 33, 77, false, 9000, 1200, 3, 55, 17, 18, 19);
    const auto read = WriteAndRead(*savemap);
    BOOST_CHECK_EQUAL(read->GetCharacterCharId(2), 2);
    BOOST_CHECK_EQUAL(read->GetCharacterName(2), "Tifa");
    BOOST_CHECK(read->IsCharacterEnabled(2));
    BOOST_CHECK(read->IsCharacterLocked(2));
    BOOST_CHECK(!read->IsCharacterBackRow(2));
    BOOST_CHECK_EQUAL(read->GetCharacterLevel(2), 33u);
    BOOST_CHECK_EQUAL(read->GetCharacterKills(2), 77u);
    BOOST_CHECK_EQUAL(read->GetCharacterExp(2), 9000u);
    BOOST_CHECK_EQUAL(read->GetCharacterExpToNext(2), 1200u);
    BOOST_CHECK_EQUAL(read->GetCharacterLimitLevel(2), 3u);
    BOOST_CHECK_EQUAL(read->GetCharacterLimitBar(2), 55u);
    BOOST_CHECK_EQUAL(read->GetCharacterWeaponId(2), 17u);
    BOOST_CHECK_EQUAL(read->GetCharacterArmorId(2), 18u);
    BOOST_CHECK_EQUAL(read->GetCharacterAccessoryId(2), 19);
}

BOOST_AUTO_TEST_CASE(TestSavemapCharacterStatsAndLimits){
    auto savemap = std::make_unique<Savemap>();
    savemap->SetCharacterInfo(0, 0, "Cloud", true, false, 1, 0, false, 0, 0, 0, 0, 0, 0, -1);
    savemap->SetCharacterStat(0, Savemap::STAT::STR, 40, 3);
    savemap->SetCharacterStat(0, Savemap::STAT::MP, 90, 11);
    savemap->SetCharacterLimitLearned(0, 1, 0, true, 7);
    savemap->SetCharacterLimitLearned(0, 2, 1, true, 0);
    const auto read = WriteAndRead(*savemap);
    BOOST_CHECK_EQUAL(read->GetCharacterStatBase(0, Savemap::STAT::STR), 40u);
    BOOST_CHECK_EQUAL(read->GetCharacterStatExtra(0, Savemap::STAT::STR), 3u);
    BOOST_CHECK_EQUAL(read->GetCharacterStatBase(0, Savemap::STAT::MP), 90u);
    BOOST_CHECK_EQUAL(read->GetCharacterStatExtra(0, Savemap::STAT::MP), 11u);
    BOOST_CHECK_EQUAL(read->GetCharacterStatBase(0, Savemap::STAT::VIT), 0u);
    BOOST_CHECK(read->IsCharacterLimitLearned(0, 1, 0));
    BOOST_CHECK(read->IsCharacterLimitLearned(0, 2, 1));
    BOOST_CHECK(!read->IsCharacterLimitLearned(0, 1, 1));
    BOOST_CHECK_EQUAL(read->GetCharacterLimitUses(0, 1), 7u);
    BOOST_CHECK_EQUAL(read->GetCharacterAccessoryId(0), -1);
}

BOOST_AUTO_TEST_CASE(TestSavemapCharacterMateriaOfWeaponAndArmor){
    auto savemap = std::make_unique<Savemap>();
    savemap->SetCharacterInfo(1, 1, "Barret", true, false, 1, 0, false, 0, 0, 0, 0, 0, 0, -1);
    savemap->SetCharacterMateria(1, true, 0, 12, 450);
    savemap->SetCharacterMateria(1, false, 3, 20, 80);
    const auto read = WriteAndRead(*savemap);
    BOOST_CHECK_EQUAL(read->GetCharacterMateriaId(1, true, 0), 12);
    BOOST_CHECK_EQUAL(read->GetCharacterMateriaAp(1, true, 0), 450u);
    BOOST_CHECK_EQUAL(read->GetCharacterMateriaId(1, false, 3), 20);
    BOOST_CHECK_EQUAL(read->GetCharacterMateriaAp(1, false, 3), 80u);
    // What was not set is empty.
    BOOST_CHECK_EQUAL(read->GetCharacterMateriaId(1, true, 1), -1);
    BOOST_CHECK_EQUAL(read->GetCharacterMateriaId(0, false, 0), -1);
}

BOOST_AUTO_TEST_CASE(TestSavemapEnemySkillsOfTheMateriaOfACharacter){
    auto savemap = std::make_unique<Savemap>();
    savemap->SetCharacterInfo(2, 2, "Tifa", true, false, 1, 0, false, 0, 0, 0, 0, 0, 0, -1);
    savemap->SetCharacterMateria(2, true, 1, 44, 0);
    savemap->SetCharacterESkillMateria(2, true, 1, 3, true);
    savemap->SetCharacterESkillMateria(2, true, 1, 20, true);
    const auto read = WriteAndRead(*savemap);
    BOOST_CHECK(read->IsCharacterMateriaESkill(2, true, 1));
    BOOST_CHECK(read->IsCharacterMateriaESkillLearned(2, true, 1, 3));
    BOOST_CHECK(read->IsCharacterMateriaESkillLearned(2, true, 1, 20));
    BOOST_CHECK(!read->IsCharacterMateriaESkillLearned(2, true, 1, 4));
    BOOST_CHECK(!read->IsCharacterMateriaESkill(2, true, 0));
}

BOOST_AUTO_TEST_CASE(TestSavemapStashAndMateriaOfEnemySkills){
    auto savemap = std::make_unique<Savemap>();
    // The materia of enemy skills keep the skills that were learned where the others keep their AP.
    savemap->SetMateriaStash(4, 12, 100);
    savemap->SetMateriaStash(5, 44, 0);
    savemap->SetESkillMateriaStash(5, 7, true);
    savemap->SetMateria(9, 44, 0);
    savemap->SetESkillMateria(9, 2, true);
    const auto read = WriteAndRead(*savemap);
    BOOST_CHECK_EQUAL(read->GetStashAtPosId(5), 44);
    BOOST_CHECK_EQUAL(read->GetStashAtPosId(4), 12);
    BOOST_CHECK_EQUAL(read->GetStashAtPosAp(4), 100u);
    BOOST_CHECK(read->IsStashAtPosESkill(5));
    BOOST_CHECK(!read->IsStashAtPosESkill(6));
    BOOST_CHECK(read->IsStashAtPosESkillLearned(5, 7));
    BOOST_CHECK(read->IsMateriaAtPosESkill(9));
    BOOST_CHECK(read->IsMateriaAtPosESkillLearned(9, 2));
    BOOST_CHECK(!read->IsMateriaAtPosESkillLearned(9, 3));
}

BOOST_AUTO_TEST_CASE(TestSavemapSettings){
    auto savemap = std::make_unique<Savemap>();
    BOOST_CHECK(!savemap->HasSetting("speed"));
    savemap->SetSetting("speed", 5);
    savemap->SetSetting("speed", 6);
    savemap->SetSetting("music", -1);
    BOOST_CHECK(savemap->HasSetting("speed"));
    BOOST_CHECK_EQUAL(savemap->GetSetting("speed"), 6);
    const auto read = WriteAndRead(*savemap);
    BOOST_CHECK(read->HasSetting("music"));
    BOOST_CHECK_EQUAL(read->GetSetting("music"), -1);
    BOOST_CHECK(!read->HasSetting("other"));
}

BOOST_AUTO_TEST_CASE(TestSavemapEmptyUntilSomethingIsRead){
    Savemap savemap;
    BOOST_CHECK(savemap.IsEmpty());
    savemap.SetMoney(5);
    const auto read = WriteAndRead(savemap);
    BOOST_CHECK(!read->IsEmpty());
}

BOOST_AUTO_TEST_CASE(TestSavemapReadOfAFileThatDoesNotExistOrIsBrokenLeavesItEmpty){
    TestLog::Ensure();
    Savemap missing;
    missing.Read("/this/file/does/not/exist.xml");
    BOOST_CHECK(missing.IsEmpty());
    const boost::filesystem::path file = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path();
    std::ofstream(file.string().c_str()) << "<savemap><unclosed></savemap>";
    Savemap broken;
    broken.Read(file.string());
    BOOST_CHECK(broken.IsEmpty());
    std::ofstream(file.string().c_str()) << "<something_else/>";
    Savemap other;
    other.Read(file.string());
    BOOST_CHECK(other.IsEmpty());
    boost::filesystem::remove(file);
}

BOOST_AUTO_TEST_CASE(TestSavemapHandlerGivesTheDataOfASavedSlot){
    SaveFolder folder;
    auto handler = std::make_unique<SavemapHandler>();
    BOOST_CHECK(handler->IsSlotEmpty(3));
    handler->SetControlKey("abcdefgh");
    handler->SetLocation(1.0f, 2.0f, 3.0f, 9, 45, "field1", "A place");
    handler->SetCharacterInfo(0, 0, "Cloud", true, false, 20, 4, true, 100, 50, 1, 10, 3, 4, 5);
    handler->SetCharacterStat(0, Savemap::STAT::DEX, 33, 2);
    handler->SetParty(0, 1, -1);
    handler->SetKeyItem(4, true);
    handler->SetSetting("speed", 3);
    handler->SetWindowColours(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12);
    BOOST_REQUIRE(handler->Save(3, false));
    BOOST_CHECK(!handler->IsSlotEmpty(3));
    BOOST_CHECK(handler->IsSlotEmpty(4));
    BOOST_CHECK_EQUAL(handler->GetSlotControlKey(3), "abcdefgh");
    BOOST_CHECK_EQUAL(handler->GetSlotLocationField(3), "field1");
    BOOST_CHECK_EQUAL(handler->GetSlotLocationName(3), "A place");
    BOOST_CHECK_EQUAL(handler->GetSlotLocationTriangle(3), 9u);
    BOOST_CHECK_EQUAL(handler->GetSlotLocationAngle(3), 45);
    BOOST_CHECK_CLOSE(handler->GetSlotLocationX(3), 1.0f, 0.001);
    BOOST_CHECK_CLOSE(handler->GetSlotLocationZ(3), 3.0f, 0.001);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterName(3, 0), "Cloud");
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterLevel(3, 0), 20u);
    BOOST_CHECK(handler->IsSlotCharacterBackRow(3, 0));
    BOOST_CHECK(handler->IsSlotCharacterEnabled(3, 0));
    BOOST_CHECK(!handler->IsSlotCharacterLocked(3, 0));
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterExp(3, 0), 100u);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterWeaponId(3, 0), 3u);
    BOOST_CHECK_EQUAL(handler->GetSlotPartyMember(3, 1), 1);
    BOOST_CHECK(handler->GetSlotKeyItem(3, 4));
    BOOST_CHECK(!handler->GetSlotKeyItem(3, 5));
    BOOST_CHECK(handler->IsSlotSettingSet(3, "speed"));
    BOOST_CHECK_EQUAL(handler->GetSlotSetting(3, "speed"), 3);
    BOOST_CHECK_EQUAL(handler->GetSlotWindowCornerColourComponent(3, 2, 0), 7u);
}

BOOST_AUTO_TEST_CASE(TestSavemapHandlerProtectsTheSlotsOfAnotherPlaythrough){
    SaveFolder folder;
    auto handler = std::make_unique<SavemapHandler>();
    handler->SetControlKey("playthrough_1");
    handler->SetMoney(10);
    BOOST_REQUIRE(handler->Save(2, false));
    // The same playthrough can save again in the slot.
    handler->SetMoney(20);
    BOOST_CHECK(handler->Save(2, false));
    BOOST_CHECK_EQUAL(handler->GetSlotMoney(2), 20u);
    // Another one can't, unless it is forced.
    handler->SetControlKey("playthrough_2");
    handler->SetMoney(30);
    BOOST_CHECK(!handler->Save(2, false));
    BOOST_CHECK_EQUAL(handler->GetSlotMoney(2), 20u);
    BOOST_CHECK(handler->Save(2, true));
    BOOST_CHECK_EQUAL(handler->GetSlotMoney(2), 30u);
    BOOST_CHECK_EQUAL(handler->GetSlotControlKey(2), "playthrough_2");
}

BOOST_AUTO_TEST_CASE(TestSavemapHandlerSlotsOutsideTheLimitAreNotSaved){
    SaveFolder folder;
    auto handler = std::make_unique<SavemapHandler>();
    handler->SetMoney(1);
    BOOST_CHECK(!handler->Save(1000, true));
}
