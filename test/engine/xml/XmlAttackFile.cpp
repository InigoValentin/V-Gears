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
#include "engine/xml/XmlAttackFile.h"

BOOST_AUTO_TEST_CASE(TestXmlAttackLoadsEverything){
    TestLog::Ensure();
    TempFile file(
      "<Attack id=\"27\" name=\"Fire\" mp=\"4\" reflectable=\"1\" additional=\"27\" additional_modifier=\"2\">"
      "<Damage><Parameter id=\"power\" value=\"20\"/><Parameter id=\"formula\" value=\"2\"/></Damage>"
      "<Target><Parameter id=\"multiple\" value=\"1\"/></Target>"
      "<Animation><Parameter id=\"camera\" value=\"6.5\"/></Animation>"
      "<Effects><Effect id=\"3\" chance=\"0.5\" mode=\"add\"/><Effect id=\"4\" chance=\"-1\" mode=\"remove\"/></Effects>"
      "<Elements><Element id=\"0\"/><Element id=\"2\"/></Elements>"
      "</Attack>"
    );
    XmlAttackFile xml(file.Path());
    AttackData attack;
    BOOST_REQUIRE(xml.LoadAttack(attack));
    BOOST_CHECK_EQUAL(attack.id, 27);
    BOOST_CHECK_EQUAL(attack.name, "Fire");
    BOOST_CHECK_EQUAL(attack.mp, 4);
    BOOST_CHECK(attack.reflectable);
    BOOST_CHECK_EQUAL(attack.additional, 27);
    BOOST_CHECK_EQUAL(attack.additional_modifier, 2);
    BOOST_CHECK_EQUAL(attack.damage.at("power"), 20.0f);
    BOOST_CHECK_EQUAL(attack.damage.at("formula"), 2.0f);
    BOOST_CHECK_EQUAL(attack.target.at("multiple"), 1.0f);
    BOOST_CHECK_EQUAL(attack.animation.at("camera"), 6.5f);
    BOOST_REQUIRE_EQUAL(attack.effects.size(), 2u);
    BOOST_CHECK_EQUAL(attack.effects[1].id, 4);
    BOOST_CHECK_EQUAL(attack.effects[1].chance, -1.0f);
    BOOST_CHECK_EQUAL(attack.effects[1].mode, "remove");
    BOOST_REQUIRE_EQUAL(attack.elements.size(), 2u);
    BOOST_CHECK_EQUAL(attack.elements[1], 2);
}

BOOST_AUTO_TEST_CASE(TestXmlAttackDefaults){
    TestLog::Ensure();
    TempFile file("<Attack/>");
    XmlAttackFile xml(file.Path());
    AttackData attack;
    BOOST_REQUIRE(xml.LoadAttack(attack));
    BOOST_CHECK_EQUAL(attack.mp, 0);
    BOOST_CHECK(!attack.reflectable);
    BOOST_CHECK_EQUAL(attack.additional, -1);
    BOOST_CHECK(attack.effects.empty());
    BOOST_CHECK(attack.damage.empty());
}

BOOST_AUTO_TEST_CASE(TestXmlAttackIgnoresUnknownTagsAndWrongChildren){
    TestLog::Ensure();
    TempFile file(
      "<Attack id=\"1\"><Mystery/><Effects><Other id=\"9\"/><Effect id=\"2\"/></Effects>"
      "<Damage><NotAParameter id=\"x\" value=\"1\"/></Damage></Attack>"
    );
    XmlAttackFile xml(file.Path());
    AttackData attack;
    BOOST_REQUIRE(xml.LoadAttack(attack));
    BOOST_CHECK_EQUAL(attack.effects.size(), 1u);
    BOOST_CHECK(attack.damage.empty());
}

BOOST_AUTO_TEST_CASE(TestXmlAttackWithAnotherRootIsRejected){
    TestLog::Ensure();
    TempFile file("<attacks/>");
    XmlAttackFile xml(file.Path());
    AttackData attack;
    BOOST_CHECK(!xml.LoadAttack(attack));
    XmlAttackFile missing("/this/file/does/not/exist.xml");
    BOOST_CHECK(!missing.LoadAttack(attack));
}

BOOST_AUTO_TEST_CASE(TestXmlAttackIndex){
    TestLog::Ensure();
    TempFile file("<attacks><attack id=\"1\" file=\"a.xml\"/><x/><attack id=\"30\" file=\"c.xml\"/></attacks>");
    const std::map<int, std::string> index = XmlAttackFile::LoadIndex(file.Path());
    BOOST_REQUIRE_EQUAL(index.size(), 2u);
    BOOST_CHECK_EQUAL(index.at(1), "a.xml");
    BOOST_CHECK_EQUAL(index.at(30), "c.xml");
    TempFile wrong("<Attack/>");
    BOOST_CHECK(XmlAttackFile::LoadIndex(wrong.Path()).empty());
}
