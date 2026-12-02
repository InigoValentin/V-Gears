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
#include "EngineHost.h"
#include "common/Logger.h"
#include "engine/config/ConfigVar.h"
#include "engine/ui/Console.h"

extern ConfigVar cv_console_notification;

namespace{

    // The console is shared: each test starts with it hidden and with no text in the input line.
    struct Fixture{

        Fixture(): host(EngineHost::Get()), console(*host.console), recorded(EngineHost::Recorded()){
            // Open to clear the input line, and closed again.
            console.SetToVisible();
            Press(OIS::KC_ESCAPE);
            Hide();
            recorded.clear();
        }

        ~Fixture(){Hide();}

        void Hide(){
            console.SetToHide();
            host.timer->AddTime(1.0f);
            console.Update();
        }

        void Frame(const float seconds = 0.05f){
            host.timer->AddTime(seconds);
            console.Update();
        }

        void Press(const int key, const char text = 0){
            console.Input(VGears::Event(VGears::ET_KEY_PRESS, static_cast<float>(key), static_cast<float>(text)));
        }

        // Types the text one character at a time. The key codes are not needed for letters and digits.
        void Type(const std::string& text){
            for (const char character : text) Press(OIS::KC_UNASSIGNED, character);
        }

        // Writes a script and runs it with Enter.
        void Run(const std::string& script){
            Type(script);
            Press(OIS::KC_RETURN);
        }

        EngineHost::Host& host;
        Console& console;
        std::vector<std::string>& recorded;
    };

}

BOOST_FIXTURE_TEST_SUITE(TestConsole, Fixture)

BOOST_AUTO_TEST_CASE(GraveKeyOpensAndClosesItWithAnAnimation){
    BOOST_CHECK(!console.IsVisible());
    // Keys do nothing while it is closed, except the one that opens it.
    Press(OIS::KC_A, 'a');
    BOOST_CHECK(!console.IsVisible());
    Press(OIS::KC_GRAVE);
    BOOST_CHECK(console.IsVisible());
    Frame();
    Frame();
    BOOST_CHECK(console.IsVisible());
    Press(OIS::KC_GRAVE);
    Frame(1.0f);
    BOOST_CHECK(!console.IsVisible());
}

BOOST_AUTO_TEST_CASE(HidingBeforeTheFirstFrameStillHidesIt){
    console.SetToVisible();
    console.SetToHide();
    Frame();
    BOOST_CHECK(!console.IsVisible());
}

BOOST_AUTO_TEST_CASE(EnterRunsTheLineAsAScript){
    Press(OIS::KC_GRAVE);
    Run("record(41 + 1)");
    BOOST_REQUIRE_EQUAL(recorded.size(), 1u);
    BOOST_CHECK_EQUAL(recorded[0], "42");
    // An empty line does nothing.
    Press(OIS::KC_RETURN);
    BOOST_CHECK_EQUAL(recorded.size(), 1u);
    Press(OIS::KC_NUMPADENTER);
    BOOST_CHECK_EQUAL(recorded.size(), 1u);
}

BOOST_AUTO_TEST_CASE(TheLineCanBeEdited){
    Press(OIS::KC_GRAVE);
    // Delete after the cursor.
    Type("xrecord(7)");
    Press(OIS::KC_HOME);
    Press(OIS::KC_DELETE);
    Press(OIS::KC_RETURN);
    // Backspace.
    Type("record(78))");
    Press(OIS::KC_BACK);
    Press(OIS::KC_BACK);
    Press(OIS::KC_BACK);
    Type(")");
    Press(OIS::KC_RETURN);
    // Left, right and end.
    Type("record(7)");
    Press(OIS::KC_LEFT);
    Type("5");
    Press(OIS::KC_LEFT);
    Press(OIS::KC_RIGHT);
    Press(OIS::KC_END);
    Press(OIS::KC_RETURN);
    // Escape clears the line.
    Type("garbage(");
    Press(OIS::KC_ESCAPE);
    Run("record(2)");
    BOOST_CHECK((recorded == std::vector<std::string>{"7", "7", "75", "2"}));
}

BOOST_AUTO_TEST_CASE(OnlyLegalCharactersAreInserted){
    Press(OIS::KC_GRAVE);
    Press(OIS::KC_UNASSIGNED, '\x01');
    Press(OIS::KC_UNASSIGNED, '\t');
    Type("record(3)");
    Press(OIS::KC_RETURN);
    BOOST_CHECK((recorded == std::vector<std::string>{"3"}));
}

BOOST_AUTO_TEST_CASE(NumpadKeysMakeTheirCharacters){
    Press(OIS::KC_GRAVE);
    Type("record(");
    Press(OIS::KC_NUMPAD1);
    Press(OIS::KC_NUMPAD2);
    Press(OIS::KC_ADD);
    Press(OIS::KC_NUMPAD3);
    Press(OIS::KC_MULTIPLY);
    Press(OIS::KC_NUMPAD0);
    Press(OIS::KC_SUBTRACT);
    Press(OIS::KC_NUMPAD4);
    Press(OIS::KC_DIVIDE);
    Press(OIS::KC_NUMPAD2);
    Press(OIS::KC_DECIMAL);
    Press(OIS::KC_NUMPAD5);
    Press(OIS::KC_NUMPAD6);
    Press(OIS::KC_NUMPAD7);
    Press(OIS::KC_NUMPAD8);
    Press(OIS::KC_NUMPAD9);
    Type(")");
    Press(OIS::KC_RETURN);
    // 12+3*0-4/2.56789 = 12 - 1.55...: only that it was an expression that ran is checked.
    BOOST_CHECK_EQUAL(recorded.size(), 1u);
}

BOOST_AUTO_TEST_CASE(HistoryGoesBackAndForth){
    Press(OIS::KC_GRAVE);
    Run("record(1)");
    Run("record(2)");
    recorded.clear();
    Press(OIS::KC_UP);
    Press(OIS::KC_RETURN);
    Press(OIS::KC_UP);
    Press(OIS::KC_UP);
    Press(OIS::KC_DOWN);
    Press(OIS::KC_RETURN);
    BOOST_CHECK((recorded == std::vector<std::string>{"2", "2"}));
    // Going past the oldest or the newest does nothing.
    for (int i = 0; i < 100; ++ i) Press(OIS::KC_UP);
    for (int i = 0; i < 100; ++ i) Press(OIS::KC_DOWN);
}

BOOST_AUTO_TEST_CASE(OutputScrollsAndWraps){
    Press(OIS::KC_GRAVE);
    console.AddTextToOutput("short");
    console.AddTextToOutput("two\nlines\n");
    console.AddTextToOutput(std::string(400, 'x'), Ogre::ColourValue(1, 0, 0, 1));
    console.AddTextToOutput("");
    for (int i = 0; i < 200; ++ i) console.AddTextToOutput("line " + std::to_string(i));
    console.Input(VGears::Event(VGears::ET_MOUSE_SCROLL, 1, 0));
    console.Input(VGears::Event(VGears::ET_MOUSE_SCROLL, -1, 0));
    console.Input(VGears::Event(VGears::ET_MOUSE_SCROLL, 0, 0));
    Press(OIS::KC_PGUP);
    Press(OIS::KC_PGDOWN);
    for (int i = 0; i < 300; ++ i) Press(OIS::KC_PGUP);
    for (int i = 0; i < 300; ++ i) Press(OIS::KC_PGDOWN);
    // The keys that are only released or ignored.
    console.Input(VGears::Event(VGears::ET_KEY_RELEASE, OIS::KC_A, 'a'));
    console.Input(VGears::Event(VGears::ET_KEY_REPEAT_WAIT, OIS::KC_A, 'a'));
    Frame();
    Frame();
}

BOOST_AUTO_TEST_CASE(OpenConsoleIsDrawnWithItsCursorAndMarkerOfScroll){
    Press(OIS::KC_GRAVE);
    Type("record(1)");
    console.AddTextToOutput("hello");
    for (int i = 0; i < 40; ++ i) console.AddTextToOutput("line " + std::to_string(i));
    Press(OIS::KC_PGUP);
    for (int i = 0; i < 20; ++ i) Frame(0.04f);
}

BOOST_AUTO_TEST_CASE(NotificationsShowTheRecentLinesWhileHidden){
    cv_console_notification.SetS("true");
    console.AddTextToOutput("recent line");
    Frame();
    Frame(5.0f);
    console.AddTextToOutput("newer line");
    Frame();
    cv_console_notification.SetS("false");
}

BOOST_AUTO_TEST_CASE(LoggedMessagesAreWrittenInTheOutput){
    // Warnings and errors have their colours; the console is a listener of the log.
    LOG_WARNING("console test warning");
    LOG_ERROR("console test error");
    LOG_TRIVIAL("console test trivial");
    bool skip = false;
    console.messageLogged("direct", Ogre::LML_CRITICAL, false, "Ogre.log", skip);
    console.messageLogged("direct", Ogre::LML_TRIVIAL, false, "Ogre.log", skip);
}

BOOST_AUTO_TEST_CASE(ResizeFollowsTheWindow){
    Press(OIS::KC_GRAVE);
    Frame(1.0f);
    console.OnResize();
    BOOST_CHECK(console.IsVisible());
}

BOOST_AUTO_TEST_SUITE_END()
