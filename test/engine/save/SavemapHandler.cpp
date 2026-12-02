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
#include <memory>
#include "TestLog.h"
#include "engine/save/Savemap.h"
#include "engine/save/SavemapHandler.h"

namespace{

    // The handler writes the saved games in the folder where it runs: a new one for each test.
    struct Fixture{

        Fixture(): previous(boost::filesystem::current_path()),
          folder(boost::filesystem::temp_directory_path() / boost::filesystem::unique_path()){
            TestLog::Ensure();
            boost::filesystem::create_directories(folder);
            boost::filesystem::current_path(folder);
            handler.reset(new SavemapHandler());
        }

        ~Fixture(){
            handler.reset();
            boost::filesystem::current_path(previous);
            boost::filesystem::remove_all(folder);
        }

        boost::filesystem::path previous;
        boost::filesystem::path folder;
        std::unique_ptr<SavemapHandler> handler;
    };

}

BOOST_FIXTURE_TEST_SUITE(TestSavemapHandler, Fixture)

BOOST_AUTO_TEST_CASE(ItemsMateriaAndStashAreSaved){
    handler->SetControlKey("items_key");
    handler->SetMoney(1234);
    handler->SetGameTime(3600);
    handler->SetCountdownTime(90);
    handler->SetItem(0, 5, 7);
    handler->SetItem(1, 6, 2);
    handler->SetMateria(0, 11, 5000);
    // An Enemy Skill materia has its id set first, and then the skills that it learned.
    handler->SetMateria(1, 20, 0);
    handler->SetESkillMateria(1, 3, true);
    handler->SetMateriaStash(0, 12, 700);
    handler->SetMateriaStash(1, 20, 0);
    handler->SetESkillMateriaStash(1, 4, true);
    handler->SetData(1, 2, 99);
    BOOST_REQUIRE(handler->Save(0, false));
    BOOST_CHECK_EQUAL(handler->GetSlotMoney(0), 1234u);
    BOOST_CHECK_EQUAL(handler->GetSlotGameTime(0), 3600u);
    BOOST_CHECK_EQUAL(handler->GetSlotCountdownTime(0), 90u);
    BOOST_CHECK_EQUAL(handler->GetSlotItemAtPosId(0, 0), 5u);
    BOOST_CHECK_EQUAL(handler->GetSlotItemAtPosQty(0, 0), 7u);
    BOOST_CHECK_EQUAL(handler->GetSlotItemAtPosId(0, 1), 6u);
    BOOST_CHECK_EQUAL(handler->GetSlotMateriaAtPosId(0, 0), 11);
    BOOST_CHECK_EQUAL(handler->GetSlotMateriaAtPosAp(0, 0), 5000u);
    BOOST_CHECK(!handler->IsSlotMateriaAtPosESkill(0, 0));
    BOOST_CHECK(handler->IsSlotMateriaAtPosESkill(0, 1));
    BOOST_CHECK(handler->IsSlotMateriaAtPosESkillLearned(0, 1, 3));
    BOOST_CHECK(!handler->IsSlotMateriaAtPosESkillLearned(0, 1, 4));
    BOOST_CHECK_EQUAL(handler->GetSlotStashAtPosId(0, 0), 12);
    BOOST_CHECK_EQUAL(handler->GetSlotStashAtPosAp(0, 0), 700u);
    BOOST_CHECK(handler->IsSlotStashAtPosESkill(0, 1));
    BOOST_CHECK(handler->IsSlotStashAtPosESkillLearned(0, 1, 4));
    BOOST_CHECK_EQUAL(handler->GetSlotData(0, 1, 2), 99);
}

BOOST_AUTO_TEST_CASE(CharactersAreSavedWithTheirStatsMateriaAndStatus){
    handler->SetControlKey("char_key");
    handler->SetCharacterInfo(1, 1, "Barret", true, true, 30, 12, false, 2000, 300, 2, 50, 7, 8, 9);
    handler->SetCharacterStat(1, Savemap::STAT::STR, 40, 5);
    handler->SetCharacterLimitLearned(1, 0, 1, true, 3);
    handler->SetCharacterMateria(1, true, 2, 14, 800);
    handler->SetCharacterMateria(1, false, 0, 15, 900);
    handler->SetCharacterMateria(1, false, 1, 20, 0);
    handler->SetCharacterESkillMateria(1, false, 1, 6, true);
    handler->SetCharacterStatus(1, 2, true);
    BOOST_REQUIRE(handler->Save(1, false));
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterCharId(1, 1), 1);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterName(1, 1), "Barret");
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterLevel(1, 1), 30u);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterKills(1, 1), 12u);
    BOOST_CHECK(handler->IsSlotCharacterEnabled(1, 1));
    BOOST_CHECK(handler->IsSlotCharacterLocked(1, 1));
    BOOST_CHECK(!handler->IsSlotCharacterBackRow(1, 1));
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterExp(1, 1), 2000u);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterExpToNext(1, 1), 300u);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterLimitLevel(1, 1), 2u);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterLimitBar(1, 1), 50u);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterWeaponId(1, 1), 7u);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterArmorId(1, 1), 8u);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterAccessoryId(1, 1), 9);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterStatBase(1, 1, Savemap::STAT::STR), 40u);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterStatExtra(1, 1, Savemap::STAT::STR), 5u);
    BOOST_CHECK(handler->IsSlotCharacterLimitLearned(1, 1, 0, 1));
    BOOST_CHECK(!handler->IsSlotCharacterLimitLearned(1, 1, 0, 0));
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterLimitUses(1, 1, 0), 3u);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterMateriaId(1, 1, true, 2), 14);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterMateriaAp(1, 1, true, 2), 800u);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterMateriaId(1, 1, false, 0), 15);
    BOOST_CHECK(!handler->IsSlotCharacterMateriaESkill(1, 1, true, 2));
    BOOST_CHECK(handler->IsSlotCharacterMateriaESkill(1, 1, false, 1));
    BOOST_CHECK(handler->IsSlotCharacterMateriaESkillLearned(1, 1, false, 1, 6));
    BOOST_CHECK(!handler->IsSlotCharacterMateriaESkillLearned(1, 1, false, 1, 5));
}

BOOST_AUTO_TEST_CASE(SlotsOutsideTheLimitGiveEmptyValues){
    const unsigned int slot = 1000;
    BOOST_CHECK(handler->IsSlotEmpty(slot));
    BOOST_CHECK_EQUAL(handler->GetSlotControlKey(slot), "");
    BOOST_CHECK_EQUAL(handler->GetSlotMoney(slot), 0u);
    BOOST_CHECK_EQUAL(handler->GetSlotGameTime(slot), 0u);
    BOOST_CHECK_EQUAL(handler->GetSlotCountdownTime(slot), 0u);
    BOOST_CHECK_EQUAL(handler->GetSlotPartyMember(slot, 0), -1);
    BOOST_CHECK_EQUAL(handler->GetSlotItemAtPosId(slot, 0), 0u);
    BOOST_CHECK_EQUAL(handler->GetSlotItemAtPosQty(slot, 0), 0u);
    BOOST_CHECK(!handler->GetSlotKeyItem(slot, 0));
    BOOST_CHECK_EQUAL(handler->GetSlotMateriaAtPosId(slot, 0), -1);
    BOOST_CHECK_EQUAL(handler->GetSlotMateriaAtPosAp(slot, 0), 0u);
    BOOST_CHECK(!handler->IsSlotMateriaAtPosESkill(slot, 0));
    BOOST_CHECK(!handler->IsSlotMateriaAtPosESkillLearned(slot, 0, 0));
    BOOST_CHECK_EQUAL(handler->GetSlotStashAtPosId(slot, 0), -1);
    BOOST_CHECK_EQUAL(handler->GetSlotStashAtPosAp(slot, 0), 0u);
    BOOST_CHECK(!handler->IsSlotStashAtPosESkill(slot, 0));
    BOOST_CHECK(!handler->IsSlotStashAtPosESkillLearned(slot, 0, 0));
    BOOST_CHECK_EQUAL(handler->GetSlotLocationX(slot), 0.0f);
    BOOST_CHECK_EQUAL(handler->GetSlotLocationY(slot), 0.0f);
    BOOST_CHECK_EQUAL(handler->GetSlotLocationZ(slot), -1.0f);
    BOOST_CHECK_EQUAL(handler->GetSlotLocationTriangle(slot), 0u);
    BOOST_CHECK_EQUAL(handler->GetSlotLocationAngle(slot), 0);
    BOOST_CHECK_EQUAL(handler->GetSlotLocationField(slot), "");
    BOOST_CHECK_EQUAL(handler->GetSlotLocationName(slot), "");
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterName(slot, 0), "");
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterLevel(slot, 0), 1u);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterKills(slot, 0), 0u);
    BOOST_CHECK(!handler->IsSlotCharacterEnabled(slot, 0));
    BOOST_CHECK(!handler->IsSlotCharacterLocked(slot, 0));
    BOOST_CHECK(!handler->IsSlotCharacterBackRow(slot, 0));
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterExp(slot, 0), 0u);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterExpToNext(slot, 0), 0u);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterLimitLevel(slot, 0), 0u);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterLimitBar(slot, 0), 0u);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterWeaponId(slot, 0), 0u);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterArmorId(slot, 0), 0u);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterStatBase(slot, 0, 0), 0u);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterStatExtra(slot, 0, 0), 0u);
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterLimitUses(slot, 0, 0), 0u);
    BOOST_CHECK(!handler->IsSlotCharacterLimitLearned(slot, 0, 0, 0));
    BOOST_CHECK_EQUAL(handler->GetSlotCharacterMateriaAp(slot, 0, true, 0), 0u);
    BOOST_CHECK(!handler->IsSlotCharacterMateriaESkill(slot, 0, true, 0));
    BOOST_CHECK(!handler->IsSlotCharacterMateriaESkillLearned(slot, 0, true, 0, 0));
    BOOST_CHECK(!handler->IsSlotSettingSet(slot, "x"));
    BOOST_CHECK_EQUAL(handler->GetSlotSetting(slot, "x"), 0);
    BOOST_CHECK_EQUAL(handler->GetSlotWindowCornerColourComponent(slot, 0, 0), 0u);
    BOOST_CHECK_EQUAL(handler->GetSlotData(slot, 0, 0), 0);
    BOOST_CHECK(handler->GetSavemap(slot) == nullptr);
}

BOOST_AUTO_TEST_CASE(EmptySlotsAreRead){
    BOOST_REQUIRE(handler->GetSavemap(0) != nullptr);
    BOOST_CHECK(handler->GetSavemap(0)->IsEmpty());
    BOOST_CHECK(handler->IsSlotEmpty(0));
    BOOST_CHECK_EQUAL(handler->GetSlotMoney(5), 0u);
}

BOOST_AUTO_TEST_CASE(TheCurrentSavemapIsClearedAndReleased){
    handler->SetItem(0, 5, 3);
    handler->SetData(1, 1, 4);
    BOOST_CHECK_EQUAL(handler->GetCurrentSavemap().GetItemAtPosQty(0), 3u);
    // The contents (items, materia and data) are cleared, and not the money or the settings.
    handler->SetMoney(55);
    handler->ClearContents();
    BOOST_CHECK_EQUAL(handler->GetCurrentSavemap().GetItemAtPosQty(0), 0u);
    BOOST_CHECK_EQUAL(handler->GetCurrentSavemap().GetData(1, 1), 0);
    BOOST_CHECK_EQUAL(handler->GetCurrentSavemap().GetMoney(), 55u);
    handler->SetMoney(66);
    BOOST_REQUIRE(handler->Save(7, true));
    handler->Release();
    // The slot is read again from the file it was written to.
    BOOST_CHECK_EQUAL(handler->GetSlotMoney(7), 66u);
    // Without a current savemap there is nothing to save.
    handler->Release();
    BOOST_CHECK(!handler->Save(8, true));
}

BOOST_AUTO_TEST_CASE(ASavemapCanBeSavedDirectly){
    Savemap savemap;
    savemap.SetControlKey("direct_key");
    savemap.SetMoney(777);
    BOOST_REQUIRE(handler->Save(savemap, 9, false));
    BOOST_CHECK_EQUAL(handler->GetSlotMoney(9), 777u);
    BOOST_CHECK_EQUAL(handler->GetCurrentSavemap().GetMoney(), 777u);
    Savemap other;
    other.SetControlKey("another_key");
    BOOST_CHECK(!handler->Save(other, 9, false));
    BOOST_CHECK(handler->Save(other, 9, true));
    BOOST_CHECK(!handler->Save(other, 1000, true));
}

BOOST_AUTO_TEST_SUITE_END()
