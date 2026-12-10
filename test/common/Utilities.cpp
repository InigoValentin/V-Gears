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
#include "common/Utilities.h"

namespace{

    std::vector<std::string> Tokens(const std::string& text){
        const Ogre::StringVector v = StringTokenise(text);
        return std::vector<std::string>(v.begin(), v.end());
    }

    typedef std::vector<std::string> List;

}

BOOST_AUTO_TEST_CASE(TestUtilitiesTokenSplitsByWhitespaceByDefault){
    BOOST_CHECK((Tokens("a b c") == List{"a", "b", "c"}));
    BOOST_CHECK((Tokens("  a \t b\n c  ") == List{"a", "b", "c"}));
    BOOST_CHECK(Tokens("").empty());
    BOOST_CHECK(Tokens("   ").empty());
    BOOST_CHECK((Tokens("single") == List{"single"}));
}

BOOST_AUTO_TEST_CASE(TestUtilitiesTokenWithOtherDelimiters){
    const Ogre::StringVector tokens = StringTokenise("UiContainer.BattleUi.widget", ".");
    BOOST_REQUIRE_EQUAL(tokens.size(), 3u);
    BOOST_CHECK_EQUAL(tokens[0], "UiContainer");
    BOOST_CHECK_EQUAL(tokens[2], "widget");
    // Empty tokens between delimiters are skipped.
    BOOST_CHECK_EQUAL(StringTokenise("a..b", ".").size(), 2u);
    BOOST_CHECK_EQUAL(StringTokenise("...", ".").size(), 0u);
}

BOOST_AUTO_TEST_CASE(TestUtilitiesTokenQuotesKeepTheSpaces){
    BOOST_CHECK((Tokens("say \"hello world\" now") == List{"say", "hello world", "now"}));
    // The default quote is the double one. Other quote characters can be given, and only the same one closes it.
    BOOST_CHECK_EQUAL(StringTokenise("a 'b c' d", " ", "", "'").size(), 3u);
    BOOST_CHECK_EQUAL(StringTokenise("a 'b \"c\" d' e", " ", "", "'\"").size(), 3u);
    BOOST_CHECK_EQUAL(Tokens("a 'b c' d").size(), 4u);
    // An open quote goes on to the end.
    BOOST_CHECK((Tokens("a \"b c") == List{"a", "b c"}));
}

BOOST_AUTO_TEST_CASE(TestUtilitiesTokenEscapeCharacter){
    // A backslash makes the next character a normal one.
    BOOST_CHECK((Tokens("a\\ b c") == List{"a b", "c"}));
    BOOST_CHECK((Tokens("say \\\"hi\\\"") == List{"say", "\"hi\""}));
    // An escape at the end of the text has nothing to protect and is dropped.
    BOOST_CHECK((Tokens("abc\\") == List{"abc"}));
}

BOOST_AUTO_TEST_CASE(TestUtilitiesTokenDelimitersThatAreKept){
    // The delimiters to preserve are tokens of their own.
    const Ogre::StringVector tokens = StringTokenise("a=b+c", "", "=+");
    BOOST_REQUIRE_EQUAL(tokens.size(), 5u);
    BOOST_CHECK_EQUAL(tokens[0], "a");
    BOOST_CHECK_EQUAL(tokens[1], "=");
    BOOST_CHECK_EQUAL(tokens[2], "b");
    BOOST_CHECK_EQUAL(tokens[3], "+");
    BOOST_CHECK_EQUAL(tokens[4], "c");
    // Inside quotes they are normal characters.
    BOOST_CHECK_EQUAL(StringTokenise("\"a=b\"", "", "=").size(), 1u);
}

BOOST_AUTO_TEST_CASE(TestUtilitiesParsePercentWithJustAPercent){
    float percent = -1, value = -1;
    ParsePercent(percent, value, "50%");
    BOOST_CHECK_EQUAL(percent, 50.0f);
    BOOST_CHECK_EQUAL(value, 0.0f);
}

BOOST_AUTO_TEST_CASE(TestUtilitiesParsePercentWithJustAValue){
    float percent = -1, value = -1;
    ParsePercent(percent, value, "120");
    BOOST_CHECK_EQUAL(percent, 0.0f);
    BOOST_CHECK_EQUAL(value, 120.0f);
}

BOOST_AUTO_TEST_CASE(TestUtilitiesParsePercentWithBothPercentAndValue){
    // 50% plus 10: the two are separated by the % sign.
    float percent = -1, value = -1;
    ParsePercent(percent, value, "50%10");
    BOOST_CHECK_EQUAL(percent, 50.0f);
    BOOST_CHECK_EQUAL(value, 10.0f);
    ParsePercent(percent, value, "25%-4");
    BOOST_CHECK_EQUAL(percent, 25.0f);
    BOOST_CHECK_EQUAL(value, -4.0f);
}

BOOST_AUTO_TEST_CASE(TestUtilitiesParsePercentOfNothingIsZero){
    float percent = -1, value = -1;
    ParsePercent(percent, value, "");
    BOOST_CHECK_EQUAL(percent, 0.0f);
    BOOST_CHECK_EQUAL(value, 0.0f);
}

BOOST_AUTO_TEST_CASE(TestUtilitiesKeyFrameTime){
    // A percent of the length of the animation, or seconds.
    BOOST_CHECK_CLOSE(ParseKeyFrameTime(10.0f, "50%"), 5.0f, 0.001);
    BOOST_CHECK_CLOSE(ParseKeyFrameTime(10.0f, "100%"), 10.0f, 0.001);
    BOOST_CHECK_CLOSE(ParseKeyFrameTime(10.0f, "2.5"), 2.5f, 0.001);
    BOOST_CHECK_EQUAL(ParseKeyFrameTime(10.0f, "0"), 0.0f);
    BOOST_CHECK_EQUAL(ParseKeyFrameTime(10.0f, ""), 0.0f);
}

BOOST_AUTO_TEST_CASE(TestUtilitiesKeyNamesAndKeysMatch){
    BOOST_CHECK_EQUAL(KeyToString(OIS::KC_RETURN), "Enter");
    BOOST_CHECK_EQUAL(KeyToString(OIS::KC_SPACE), "Space");
    BOOST_CHECK_EQUAL(KeyToString(OIS::KC_A), "A");
    BOOST_CHECK_EQUAL(KeyToString(OIS::KC_F12), "F12");
    BOOST_CHECK_EQUAL(KeyToString(OIS::KC_NUMPADENTER), "NumEnter");
    BOOST_CHECK_EQUAL(int(StringToKey("Enter")), int(OIS::KC_RETURN));
    BOOST_CHECK_EQUAL(int(StringToKey("Down")), int(OIS::KC_DOWN));
    BOOST_CHECK_EQUAL(int(StringToKey("PGDN")), int(OIS::KC_PGDOWN));
    // The default keys of L2 and R2.
    BOOST_CHECK_EQUAL(int(StringToKey("HOME")), int(OIS::KC_HOME));
    BOOST_CHECK_EQUAL(int(StringToKey("END")), int(OIS::KC_END));
}

BOOST_AUTO_TEST_CASE(TestUtilitiesEveryNamedKeyRoundTrips){
    // Each key that has a name goes to the same key through its name.
    for (int code = 0; code < 256; ++ code){
        const OIS::KeyCode key = static_cast<OIS::KeyCode>(code);
        const std::string name = KeyToString(key);
        if (name == "UNASSIGNED") continue;
        BOOST_CHECK_MESSAGE(StringToKey(name) == key, "the key " << code << " (" << name << ")");
    }
}

BOOST_AUTO_TEST_CASE(TestUtilitiesUnknownKeysAreUnassigned){
    BOOST_CHECK_EQUAL(KeyToString(OIS::KC_UNASSIGNED), "UNASSIGNED");
    BOOST_CHECK_EQUAL(KeyToString(OIS::KC_GRAVE), "UNASSIGNED");
    BOOST_CHECK_EQUAL(int(StringToKey("")), int(OIS::KC_UNASSIGNED));
    BOOST_CHECK_EQUAL(int(StringToKey("NoSuchKey")), int(OIS::KC_UNASSIGNED));
    // The names are case sensitive.
    BOOST_CHECK_EQUAL(int(StringToKey("enter")), int(OIS::KC_UNASSIGNED));
}

BOOST_AUTO_TEST_CASE(TestUtilitiesReadAttributesOfANode){
    TestLog::Ensure();
    TiXmlDocument doc;
    doc.Parse("<n i=\"7\" f=\"1.5\" s=\"text\" b=\"true\" v=\"1 2 3\"/>");
    TiXmlNode* node = doc.RootElement();
    BOOST_CHECK_EQUAL(GetInt(node, "i"), 7);
    BOOST_CHECK_EQUAL(GetFloat(node, "f"), 1.5f);
    BOOST_CHECK_EQUAL(GetString(node, "s"), "text");
    BOOST_CHECK(GetBool(node, "b"));
    BOOST_CHECK(GetVector3(node, "v") == Ogre::Vector3(1, 2, 3));
    // Missing values give the default.
    BOOST_CHECK_EQUAL(GetInt(node, "none", 4), 4);
    BOOST_CHECK_EQUAL(GetString(node, "none", "d"), "d");
    BOOST_CHECK(!GetBool(node, "none"));
}
