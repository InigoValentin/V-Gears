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
#include "engine/xml/XmlMapsFile.h"
#include "engine/xml/XmlTextsFile.h"

BOOST_AUTO_TEST_CASE(TestXmlMapsFindsTheFileOfAMap){
    TestLog::Ensure();
    TempFile file("<maps><map name=\"a\" file_name=\"a.xml\"/><map name=\"b\" file_name=\"b.xml\"/></maps>");
    XmlMapsFile maps(file.Path());
    BOOST_CHECK_EQUAL(maps.GetMapFileNameByName("a"), "a.xml");
    BOOST_CHECK_EQUAL(maps.GetMapFileNameByName("b"), "b.xml");
    BOOST_CHECK_EQUAL(maps.GetMapFileNameByName("c"), "");
}

BOOST_AUTO_TEST_CASE(TestXmlMapsListsTheNames){
    TestLog::Ensure();
    TempFile file("<maps><map name=\"a\" file_name=\"a.xml\"/><other name=\"x\"/><map name=\"b\" file_name=\"b.xml\"/></maps>");
    XmlMapsFile maps(file.Path());
    Ogre::StringVector names;
    maps.GetMapNames(names);
    BOOST_REQUIRE_EQUAL(names.size(), 2u);
    BOOST_CHECK_EQUAL(names[0], "a");
    BOOST_CHECK_EQUAL(names[1], "b");
}

BOOST_AUTO_TEST_CASE(TestXmlMapsWithAnotherRootIsNotAMapsFile){
    TestLog::Ensure();
    TempFile file("<other><map name=\"a\" file_name=\"a.xml\"/></other>");
    XmlMapsFile maps(file.Path());
    BOOST_CHECK_EQUAL(maps.GetMapFileNameByName("a"), "");
    Ogre::StringVector names;
    maps.GetMapNames(names);
    BOOST_CHECK(names.empty());
}

BOOST_AUTO_TEST_CASE(TestXmlMapsOfAMissingFileIsEmpty){
    TestLog::Ensure();
    XmlMapsFile maps("/this/file/does/not/exist.xml");
    BOOST_CHECK_EQUAL(maps.GetMapFileNameByName("a"), "");
}

BOOST_AUTO_TEST_CASE(TestXmlTextsListsTheLanguages){
    TestLog::Ensure();
    TempFile file("<texts><language name=\"english\"/><junk/><language name=\"french\"/></texts>");
    XmlTextsFile texts(file.Path());
    Ogre::StringVector languages;
    texts.GetAvailableLanguages(languages);
    BOOST_REQUIRE_EQUAL(languages.size(), 2u);
    BOOST_CHECK_EQUAL(languages[1], "french");
    TempFile wrong("<maps/>");
    XmlTextsFile other(wrong.Path());
    Ogre::StringVector none;
    other.GetAvailableLanguages(none);
    BOOST_CHECK(none.empty());
}
