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
#include "TempFile.h"
#include "TestLog.h"
#include "engine/xml/XmlBattleCharactersFile.h"
#include "engine/xml/XmlBattleScenesFile.h"

BOOST_AUTO_TEST_CASE(TestXmlBattleCharacters){
    TestLog::Ensure();
    TempFile file(
      "<characters>"
      "<character id=\"0\"><model file=\"cloud.xml\" name=\"Cloud\"/><model file=\"cloud2.xml\" name=\"Alt\"/><note/></character>"
      "<other/>"
      "<character id=\"2\"/>"
      "</characters>"
    );
    XmlBattleCharactersFile xml(file.Path());
    const auto characters = xml.GetCharacters();
    BOOST_REQUIRE_EQUAL(characters.size(), 2u);
    BOOST_CHECK_EQUAL(characters[0].id, 0);
    BOOST_REQUIRE_EQUAL(characters[0].models.size(), 2u);
    BOOST_CHECK_EQUAL(characters[0].models[1].model, "cloud2.xml");
    BOOST_CHECK_EQUAL(characters[0].models[1].name, "Alt");
    BOOST_CHECK_EQUAL(characters[1].id, 2);
    BOOST_CHECK(characters[1].models.empty());
}

BOOST_AUTO_TEST_CASE(TestXmlBattleCharactersWithAnotherRootIsEmpty){
    TestLog::Ensure();
    TempFile file("<scenes><character id=\"1\"/></scenes>");
    XmlBattleCharactersFile xml(file.Path());
    BOOST_CHECK(xml.GetCharacters().empty());
}

BOOST_AUTO_TEST_CASE(TestXmlBattleScenes){
    TestLog::Ensure();
    TempFile file(
      "<scenes><scene id=\"1\" file=\"a.xml\" description=\"First\"/><x/><scene id=\"5\" file=\"b.xml\"/></scenes>"
    );
    XmlBattleScenesFile xml(file.Path());
    const auto scenes = xml.GetScenes();
    BOOST_REQUIRE_EQUAL(scenes.size(), 2u);
    BOOST_CHECK_EQUAL(scenes[0].id, 1);
    BOOST_CHECK_EQUAL(scenes[0].model, "a.xml");
    BOOST_CHECK_EQUAL(scenes[0].description, "First");
    BOOST_CHECK_EQUAL(scenes[1].id, 5);
    BOOST_CHECK_EQUAL(scenes[1].description, "");
}

BOOST_AUTO_TEST_CASE(TestXmlBattleScenesWithAnotherRootIsEmpty){
    TestLog::Ensure();
    TempFile file("<characters/>");
    XmlBattleScenesFile xml(file.Path());
    BOOST_CHECK(xml.GetScenes().empty());
}
