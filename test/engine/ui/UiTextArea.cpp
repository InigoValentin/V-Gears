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
#include <tinyxml.h>
#include "EngineHost.h"
#include "engine/ui/UiManager.h"
#include "engine/ui/UiSprite.h"
#include "engine/ui/UiTextArea.h"
#include "engine/ui/UiTextParser.h"

namespace{

    // A visible text area of 160x48 pixels (20 letters of 8 pixels, and three lines of 16) with the test font.
    struct Fixture{

        Fixture(): host(EngineHost::Get()), area("area"){
            area.SetFont("test");
            area.SetVisible(true);
            area.SetWidth(0, 160);
            area.SetHeight(0, 48);
        }

        // One frame: the widget updates and it is drawn.
        void Frame(const float seconds = 0.1f){
            host.timer->AddTime(seconds);
            area.Update();
            area.Render();
        }

        void Frames(const int count, const float seconds = 0.1f){
            for (int i = 0; i < count; ++ i) Frame(seconds);
        }

        EngineHost::Host& host;
        UiTextArea area;
    };

}

BOOST_FIXTURE_TEST_SUITE(TestUiTextArea, Fixture)

BOOST_AUTO_TEST_CASE(PlainTextIsShownAtOnce){
    BOOST_CHECK(area.GetFont() != nullptr);
    BOOST_CHECK_EQUAL(area.GetFont()->GetName(), "test");
    area.SetText("HELLO");
    BOOST_CHECK_EQUAL(area.GetTextSize(), 5u);
    Frames(2);
    BOOST_CHECK(area.GetTextState() == TS_DONE);
    area.TextClear();
    BOOST_CHECK_EQUAL(area.GetTextSize(), 0u);
}

BOOST_AUTO_TEST_CASE(TextWithXmlMarkAndInvalidXml){
    area.SetText("A<colour value=\"1 0 0\">B</colour>C");
    BOOST_CHECK_EQUAL(area.GetTextSize(), 3u);
    // What can be read of a broken text is shown, and the error is only logged.
    area.SetText("A<colour");
    area.SetText(Ogre::UTFString("A<b"));
    area.SetText(Ogre::UTFString("OK"));
    Frames(1);
    BOOST_CHECK_EQUAL(area.GetTextSize(), 2u);
}

BOOST_AUTO_TEST_CASE(SlowTextShowsMoreLettersAsTimePasses){
    area.SetTextPrintSpeed(0);
    area.SetText("ABCDEFGHIJKLMNOPQRST");
    Frame(0.01f);
    const float first = area.GetTextLimit();
    Frames(3, 0.01f);
    BOOST_CHECK(area.GetTextLimit() > first);
    BOOST_CHECK(area.GetTextState() == TS_SHOW_TEXT);
    // Pressing the button makes it faster.
    const float before = area.GetTextLimit();
    area.InputPressed();
    Frame(0.01f);
    area.InputRepeated();
    Frame(0.01f);
    BOOST_CHECK(area.GetTextLimit() > before);
    Frames(60);
    BOOST_CHECK(area.GetTextState() == TS_DONE);
}

BOOST_AUTO_TEST_CASE(FastPrintSpeedIsHandled){
    area.SetTextPrintSpeed(200);
    area.SetText("ABCDEFGHIJ");
    Frames(3);
    BOOST_CHECK(area.GetTextLimit() > 0);
}

BOOST_AUTO_TEST_CASE(PauseOkWaitsForTheButton){
    area.SetText("AB<pause_ok/>CD");
    Frames(3);
    BOOST_CHECK(area.GetTextState() == TS_PAUSE_OK);
    Frames(3);
    BOOST_CHECK(area.GetTextState() == TS_PAUSE_OK);
    area.InputPressed();
    Frames(2);
    BOOST_CHECK(area.GetTextState() == TS_DONE);
}

BOOST_AUTO_TEST_CASE(PauseWaitsTheSeconds){
    area.SetText("AB<pause time=\"60\"/>CD");
    Frames(2, 0.01f);
    BOOST_CHECK(area.GetTextState() == TS_PAUSE_TIME);
    BOOST_CHECK_CLOSE(area.GetPauseTime(), 2.0f, 2.0f);
    Frames(10, 0.1f);
    BOOST_CHECK(area.GetTextState() == TS_PAUSE_TIME);
    Frames(60, 0.1f);
    BOOST_CHECK(area.GetTextState() == TS_DONE);
}

BOOST_AUTO_TEST_CASE(NextPageRemovesThePreviousPage){
    area.SetText("AB<next_page/>CD");
    Frames(2);
    BOOST_CHECK(area.GetTextState() == TS_NEXT_PAGE);
    area.InputPressed();
    Frames(3);
    BOOST_CHECK_EQUAL(area.GetTextSize(), 2u);
    BOOST_CHECK(area.GetTextState() == TS_DONE);
}

BOOST_AUTO_TEST_CASE(TextBelowTheAreaOverflowsAndScrolls){
    area.SetTextScrollTime(0.2f);
    area.SetText("AAAAAAAAAAAAAAAAAAAA BBBBBBBBBBBBBBBBBBBB CCCCCCCCCCCCCCCCCCCC DDDDDDDDDDDDDDDDDDDD EEEEEEEEEEEEEEEEEEEE");
    Frames(2);
    BOOST_CHECK(area.GetTextState() == TS_OVERFLOW);
    area.InputPressed();
    Frame();
    BOOST_CHECK(area.GetTextState() == TS_SCROLL_TEXT);
    Frames(4);
    BOOST_CHECK(area.GetTextState() != TS_SCROLL_TEXT);
}

BOOST_AUTO_TEST_CASE(VariablesAreReplacedInTheText){
    BOOST_CHECK_EQUAL(area.GetVariable("name"), "");
    area.SetVariable("name", "AB");
    BOOST_CHECK_EQUAL(area.GetVariable("name"), "AB");
    area.SetText("X<variable name=\"name\"/>Y");
    Frame();
    const unsigned int with_two = area.GetTextSize();
    area.SetVariable("name", "ABCD");
    BOOST_CHECK_EQUAL(area.GetTextSize(), with_two + 2);
    area.SetVariable("name", "A");
    BOOST_CHECK_EQUAL(area.GetTextSize(), with_two - 1);
    area.SetVariable("", "ignored");
    BOOST_CHECK_EQUAL(area.GetVariable(""), "");
}

BOOST_AUTO_TEST_CASE(VariablesKeepTheirColumnsWhenTheyChange){
    area.SetText("<variable name=\"count\" width=\"5\"/>");
    const unsigned int size = area.GetTextSize();
    area.SetVariable("count", "42");
    BOOST_CHECK_EQUAL(area.GetTextSize(), size);
}

BOOST_AUTO_TEST_CASE(TimerUpdatesItsVariable){
    area.SetText("<timer/>");
    // The game timer counts down.
    host.timer->SetGameTimer(125);
    Frame();
    BOOST_CHECK_EQUAL(area.GetVariable(UiTextParser::TIMER_VARIABLE), " 2; 4");
}

BOOST_AUTO_TEST_CASE(NumbersFillTheSpacesOfTheText){
    area.SetText("HP       END");
    const unsigned int size = area.GetTextSize();
    area.PutNumber("42", 7);
    BOOST_CHECK_EQUAL(area.GetTextSize(), size);
    area.PutNumber("42", 0);
    area.PutNumber("42", 20);
}

BOOST_AUTO_TEST_CASE(AlignmentAndPadding){
    area.SetPadding(1, 2, 3, 4);
    area.SetTextAlign(UiTextArea::CENTER);
    area.SetText("AB");
    Frames(2);
    area.SetTextAlign(UiTextArea::RIGHT);
    area.SetText("AB");
    Frames(2);
    BOOST_CHECK(area.GetTextState() == TS_DONE);
}

BOOST_AUTO_TEST_CASE(NamesComeFromTheTextHandler){
    // The names are shared with the other tests: this one starts with the ones that the game has before it knows the party.
    EngineHost::Get().texts->SetCharacterName(0, "CHAR_0");
    area.SetText("<character id=\"0\"/>");
    BOOST_CHECK_EQUAL(area.GetTextSize(), std::string("CHAR_0").size());
    area.SetText("<party pos=\"0\"/>");
}

BOOST_AUTO_TEST_CASE(ImagesInTheTextAreSprites){
    static TiXmlDocument prototype;
    prototype.Parse("<prototype><sprite name=\"icon\" image=\"system/blank.png\" y=\"2\" width=\"16\" height=\"16\"/></prototype>");
    host.ui->AddPrototype("TextAreaSprite", prototype.RootElement());
    area.SetText("A<image sprite=\"icon\"/>B<image sprite=\"missing\"/>");
    BOOST_CHECK_EQUAL(area.GetNumberOfChildren(), 1u);
    Frames(2);
    BOOST_CHECK(area.GetChild("icon") != nullptr);
    area.TextClear();
    BOOST_CHECK_EQUAL(area.GetNumberOfChildren(), 0u);
}

BOOST_AUTO_TEST_CASE(TooMuchTextIsRejectedAndMissingFontIsLogged){
    area.SetText(std::string(9000, 'A').c_str());
    BOOST_CHECK_EQUAL(area.GetTextSize(), 0u);
    area.SetFont("nofont");
    UiTextArea without_font("without_font");
    without_font.SetVisible(true);
    without_font.SetText("A");
    without_font.UpdateGeometry();
}

BOOST_AUTO_TEST_SUITE_END()
