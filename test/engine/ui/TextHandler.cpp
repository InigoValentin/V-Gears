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

#include "engine/ui/TextHandler.h"

#include <boost/test/unit_test.hpp>
#include <tinyxml.h>
#include "EngineHost.h"


namespace{
    std::string TextOf(const char* xml){
        TiXmlDocument document;
        document.Parse(xml);
        return TextHandler::ExtractText(
          document.RootElement(), [](int id){return std::string("Name") + std::to_string(id);}
        );
    }
}

BOOST_AUTO_TEST_CASE(TestTextHandlerExtractTextPlain){
    BOOST_CHECK_EQUAL(TextOf("<dialog>Sector 5</dialog>"), "Sector 5");
    BOOST_CHECK_EQUAL(TextOf("<dialog></dialog>"), "");
}

BOOST_AUTO_TEST_CASE(TestTextHandlerExtractTextStartsWithACharacterName){
    // The map name of the house of Tifa. It starts with a tag, which crashed the game.
    BOOST_CHECK_EQUAL(TextOf("<dialog><character id=\"3\" />&apos;s House</dialog>"), "Name3's House");
}

BOOST_AUTO_TEST_CASE(TestTextHandlerExtractTextKeepsTheContentOfOtherTags){
    BOOST_CHECK_EQUAL(
      TextOf("<dialog>A<colour value=\"1 0 0\">[SAVE]</colour>B</dialog>"), "A[SAVE]B"
    );
}

BOOST_AUTO_TEST_CASE(TestTextHandlerCharacterAndPartyNames){
    TextHandler& texts = *EngineHost::Get().texts;
    BOOST_CHECK_EQUAL(texts.GetCharacterName(3), "CHAR_3");
    BOOST_CHECK_EQUAL(texts.GetCharacterName(11), "UNKNOWN_CHAR_11");
    BOOST_CHECK_EQUAL(texts.GetCharacterName(-1), "UNKNOWN_CHAR_-1");
    texts.SetCharacterName(0, "Cloud");
    texts.SetCharacterName(99, "Nobody");
    BOOST_CHECK_EQUAL(texts.GetCharacterName(0), "Cloud");
    texts.SetParty(0, 3, -1);
    BOOST_CHECK((texts.GetParty() == std::vector<int>{0, 3, -1}));
    BOOST_CHECK_EQUAL(texts.GetPartyCharacterName(1), "Cloud");
    BOOST_CHECK_EQUAL(texts.GetPartyCharacterName(2), "CHAR_3");
    BOOST_CHECK_EQUAL(texts.GetPartyCharacterName(3), "");
    // The position of the message is the one that the number says, which was added to the text itself.
    BOOST_CHECK_EQUAL(texts.GetPartyCharacterName(4), "UNKNOWN_PARTY_POS_4");
    BOOST_CHECK_EQUAL(texts.GetPartyCharacterName(0), "UNKNOWN_PARTY_POS_0");
    texts.SetCharacterName(0, "CHAR_0");
}

BOOST_AUTO_TEST_CASE(TestTextHandlerKeepsTextsAndDialogs){
    TextHandler& texts = *EngineHost::Get().texts;
    // The names are shared with the other tests: this one starts with the ones that the game has before it knows the party.
    texts.SetCharacterName(0, "CHAR_0");
    TiXmlDocument document;
    document.Parse("<text>One</text>");
    texts.AddText("th_text", document.RootElement()->Clone());
    document.Clear();
    document.Parse("<dialog>Hi <character id=\"0\"/></dialog>");
    texts.AddDialog("th_dialog", document.RootElement()->Clone(), 120, 30);
    BOOST_CHECK(texts.GetText("th_text") != nullptr);
    BOOST_CHECK(texts.GetText("th_missing") == nullptr);
    float width = 0, height = 0;
    BOOST_CHECK(texts.GetDialog("th_dialog", width, height) != nullptr);
    BOOST_CHECK_EQUAL(width, 120.0f);
    BOOST_CHECK_EQUAL(height, 30.0f);
    BOOST_CHECK(texts.GetDialog("th_missing", width, height) == nullptr);
    BOOST_CHECK_EQUAL(texts.GetDialogText("th_dialog"), "Hi CHAR_0");
    BOOST_CHECK_EQUAL(texts.GetDialogText("th_missing"), "");
}
