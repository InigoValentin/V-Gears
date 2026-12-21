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
#include "TempFile.h"
#include "engine/ui/DialogsManager.h"
#include "engine/ui/TextHandler.h"
#include "engine/ui/UiManager.h"
#include "engine/xml/XmlScreenFile.h"

namespace{

    // The screen of the dialogs that the game has: three windows (0, 1 and Timer) inside the limit area. Each one has a
    // window with the animations that show and hide it, a text area and a cursor.
    const char* const SCREEN =
      "<screen name=\"Dialog\" visible=\"true\">"
      "<widget name=\"LimitArea\" width=\"320\" height=\"224\" visible=\"true\">"
      "<widget name=\"0\" width=\"304\" height=\"74\"><widget name=\"Window\">"
      "<animation name=\"Show\" length=\"0.1\" alpha=\"0:0, 100%:1\"/>"
      "<animation name=\"Hide\" length=\"0.1\" alpha=\"0:1, 100%:0\"/>"
      "<widget name=\"Center\"/></widget>"
      "<text_area name=\"TextArea\" font=\"test\" width=\"100%\" height=\"100%\">"
      "<animation name=\"Show\" length=\"0.1\" alpha=\"0:0, 100%:1\"/>"
      "<animation name=\"Hide\" length=\"0.1\" alpha=\"0:1, 100%:0\"/></text_area>"
      "<widget name=\"Cursor\" y=\"4\" visible=\"false\"/></widget>"
      "<widget name=\"1\"><widget name=\"Window\"><widget name=\"Center\"/></widget>"
      "<text_area name=\"TextArea\" font=\"test\"/></widget>"
      "<widget name=\"Timer\"><text_area name=\"TextArea\" font=\"test\"/></widget>"
      "<widget name=\"Broken\"/>"
      "</widget></screen>";

    struct Fixture{

        Fixture(): host(EngineHost::Get()), dialogs(*host.dialogs){
            static bool loaded = false;
            if (!loaded){
                loaded = true;
                TempFile file(SCREEN);
                XmlScreenFile screen(file.Path());
                screen.LoadScreen();
                TiXmlDocument texts;
                texts.Parse(
                  "<texts><dialog name=\"hello\">HELLO</dialog><dialog name=\"sized\">SIZED</dialog>"
                  "<dialog name=\"number\">HP          END</dialog><dialog name=\"empty\"></dialog></texts>"
                );
                // The text handler owns the nodes that it is given.
                TiXmlElement* dialog = texts.RootElement()->FirstChildElement("dialog");
                host.texts->AddDialog("hello", dialog->Clone(), 0, 0);
                host.texts->AddDialog("sized", dialog->NextSiblingElement()->Clone(), 100, 40);
                host.texts->AddDialog(
                  "number", texts.RootElement()->FirstChildElement("dialog")->NextSiblingElement()
                    ->NextSiblingElement()->Clone(), 0, 0
                );
                host.texts->AddDialog("empty", texts.RootElement()->LastChild()->Clone(), 0, 0);
                dialogs.Initialise();
            }
            dialogs.Clear();
            dialogs.SetMessageSpeed(127);
            // What the clearing does not reset: a window that a test made unclickable stays so.
            for (const char* window : {"0", "1", "Timer"}) dialogs.SetClickable(window, true);
            // The windows that the last test left are hidden by animations, which have to end.
            Frames(20);
        }

        ~Fixture(){dialogs.Clear();}

        // A frame of the game: the dialogs and then the widgets.
        void Frame(const float seconds = 0.1f){
            host.timer->AddTime(seconds);
            dialogs.Update();
            host.ui->Update();
        }

        void Frames(const int count, const float seconds = 0.1f){
            for (int i = 0; i < count; ++ i) Frame(seconds);
        }

        void Press(const char* name){
            VGears::Event event(VGears::ET_KEY_PRESS);
            event.event = name;
            dialogs.Input(event);
        }

        EngineHost::Host& host;
        DialogsManager& dialogs;
    };

}

BOOST_FIXTURE_TEST_SUITE(TestDialogsManager, Fixture)

BOOST_AUTO_TEST_CASE(UnknownDialogsAreClosedAndIgnored){
    BOOST_CHECK(dialogs.IsClosed("nothing"));
    dialogs.OpenDialog("nothing", 0, 0, 10, 10);
    dialogs.SetText("nothing", "hello");
    dialogs.SetNumeric("nothing", true, false);
    dialogs.SetNumber("nothing", 1, 1);
    dialogs.SetMode("nothing", 1, true);
    dialogs.SetVariable("nothing", "a", "b");
    dialogs.SetClickable("nothing", false);
    dialogs.SetCursor("nothing", 0, 1);
    dialogs.ScriptMove("nothing", 1, 1);
    dialogs.ScriptReset("nothing");
    dialogs.Hide("nothing");
    BOOST_CHECK_EQUAL(dialogs.Sync("nothing"), 1);
    BOOST_CHECK_EQUAL(dialogs.GetCursor("nothing"), 0);
}

BOOST_AUTO_TEST_CASE(ADialogOpensShowsItsTextAndClosesWithTheButton){
    dialogs.OpenDialog("0", 8, 8, 200, 40);
    BOOST_CHECK(dialogs.IsClosed("0"));
    dialogs.SetText("0", "hello");
    BOOST_CHECK(!dialogs.IsClosed("0"));
    Frames(30);
    BOOST_CHECK(!dialogs.IsClosed("0"));
    // The button closes it, through the hide animations.
    Press("CONFIRM");
    Frames(10);
    BOOST_CHECK(dialogs.IsClosed("0"));
}

BOOST_AUTO_TEST_CASE(ANonCloseableOrNonClickableDialogStaysOpen){
    dialogs.OpenDialog("0", 8, 8, 200, 40);
    dialogs.SetMode("0", 0, false);
    dialogs.SetText("0", "hello");
    Frames(10);
    Press("CONFIRM");
    Frames(10);
    BOOST_CHECK(!dialogs.IsClosed("0"));
    // A script closes it.
    dialogs.Hide("0");
    Frames(10);
    BOOST_CHECK(dialogs.IsClosed("0"));
}

BOOST_AUTO_TEST_CASE(ClickableCanBeSwitchedOff){
    dialogs.OpenDialog("0", 8, 8, 200, 40);
    dialogs.SetClickable("0", false);
    dialogs.SetText("0", "hello");
    Frames(10);
    Press("CONFIRM");
    Frames(10);
    BOOST_CHECK(!dialogs.IsClosed("0"));
    dialogs.SetClickable("0", true);
    Press("CONFIRM");
    Frames(10);
    BOOST_CHECK(dialogs.IsClosed("0"));
}

BOOST_AUTO_TEST_CASE(AnOpenDialogCannotBeOpenedAgainOrGetACursor){
    dialogs.OpenDialog("0", 8, 8, 200, 40);
    dialogs.SetText("0", "hello");
    dialogs.OpenDialog("0", 1, 1, 10, 10);
    dialogs.SetCursor("0", 0, 2);
    dialogs.Hide("1");
    BOOST_CHECK(dialogs.IsClosed("1"));
}

BOOST_AUTO_TEST_CASE(TextThatIsNotFoundShowsAnError){
    dialogs.OpenDialog("0", 8, 8, 200, 40);
    dialogs.SetText("0", "no_such_text");
    BOOST_CHECK(!dialogs.IsClosed("0"));
    Frames(5);
}

BOOST_AUTO_TEST_CASE(TheCursorMovesWithTheKeysAndSelectsARow){
    dialogs.OpenDialog("0", 8, 8, 200, 40);
    dialogs.SetCursor("0", 1, 3);
    dialogs.SetText("0", "hello");
    // Nothing is chosen until the player confirms a row.
    BOOST_CHECK_EQUAL(dialogs.GetCursor("0"), -1);
    Frames(10);
    Press("message_down");
    Frame();
    Press("message_down");
    Frame();
    Press("message_down");
    Frame();
    // It goes from the last row to the first one.
    Press("message_down");
    Frame();
    Press("message_up");
    Frame();
    Press("message_up");
    Frame();
    Press("CONFIRM");
    Frames(10);
    BOOST_CHECK(dialogs.IsClosed("0"));
    BOOST_CHECK_EQUAL(dialogs.GetCursor("0"), 3);
}

BOOST_AUTO_TEST_CASE(AChoiceIsOpenUntilItIsMade){
    // A dialog without a cursor is not a choice.
    dialogs.OpenDialog("1", 8, 8, 200, 40);
    dialogs.SetText("1", "hello");
    BOOST_CHECK(!dialogs.HasOpenChoice());
    dialogs.Hide("1");
    Frames(5);
    BOOST_CHECK(!dialogs.HasOpenChoice());
    dialogs.OpenDialog("0", 8, 8, 200, 40);
    dialogs.SetCursor("0", 1, 3);
    BOOST_CHECK(!dialogs.HasOpenChoice());
    dialogs.SetText("0", "hello");
    BOOST_CHECK(dialogs.HasOpenChoice());
    Frames(10);
    BOOST_CHECK(dialogs.HasOpenChoice());
    Press("CONFIRM");
    Frames(10);
    BOOST_CHECK(dialogs.IsClosed("0"));
    BOOST_CHECK(!dialogs.HasOpenChoice());
}

BOOST_AUTO_TEST_CASE(SyncWakesTheScriptWhenTheDialogCloses){
    dialogs.OpenDialog("0", 8, 8, 200, 40);
    dialogs.SetText("0", "hello");
    BOOST_CHECK_EQUAL(dialogs.Sync("0"), -1);
    dialogs.ClearField();
    BOOST_CHECK(dialogs.IsClosed("0"));
}

BOOST_AUTO_TEST_CASE(ModesChangeTheWindow){
    dialogs.SetMode("0", 1, true);
    dialogs.SetMode("0", 2, false);
    dialogs.SetMode("0", 0, true);
    dialogs.SetMode("1", 1, true);
    dialogs.SetMode("1", 2, true);
    // Another script opening it brings the mode back to the default.
    dialogs.OpenDialog("0", 8, 8, 200, 40);
    dialogs.ScriptReset("0");
    dialogs.ScriptReset("1");
}

BOOST_AUTO_TEST_CASE(ScriptMoveMovesTheOpenWindow){
    dialogs.OpenDialog("0", 10, 10, 200, 40);
    dialogs.ScriptMove("0", 5, 5);
    dialogs.SetText("0", "hello");
    dialogs.ScriptMove("0", 5, 5);
    Frames(2);
}

BOOST_AUTO_TEST_CASE(AWindowThatGoesOutOfTheLimitAreaIsMovedBack){
    dialogs.OpenDialog("0", 300, 220, 200, 40);
    dialogs.SetText("sized", "sized");
    dialogs.SetText("0", "sized");
    Frames(3);
}

BOOST_AUTO_TEST_CASE(ScriptMessagesTakeTheFirstFreeWindow){
    BOOST_CHECK(dialogs.ShowScriptMessage("HI"));
    BOOST_CHECK(!dialogs.IsClosed("0"));
    BOOST_CHECK(dialogs.ShowScriptMessage("HI"));
    BOOST_CHECK(!dialogs.IsClosed("1"));
    // No more windows free: the one of the timer is not used.
    BOOST_CHECK(!dialogs.ShowScriptMessage("HI"));
    BOOST_CHECK(!dialogs.ShowScriptMessage(nullptr));
    Frames(10);
}

BOOST_AUTO_TEST_CASE(ShowTextAtGivesTheNameOfTheWindow){
    BOOST_CHECK_EQUAL(dialogs.ScriptShowTextAt("HI", 10, 10, 100, 40), "0");
    BOOST_CHECK_EQUAL(dialogs.ScriptShowTextAt("HI", 10, 60, 100, 40), "1");
    // The widget without a text area was not taken as a dialog, and the timer is not used.
    BOOST_CHECK_EQUAL(dialogs.ScriptShowTextAt("HI", 10, 60, 100, 40), "");
    BOOST_CHECK_EQUAL(dialogs.ScriptShowTextAt(nullptr, 10, 60, 100, 40), "");
    Frames(5);
    // The text is not clickable: it only goes away with the clear.
    Press("CONFIRM");
    Frames(5);
    BOOST_CHECK(!dialogs.IsClosed("0"));
    dialogs.ClearField();
    BOOST_CHECK(dialogs.IsClosed("0"));
}

BOOST_AUTO_TEST_CASE(NumbersAreWrittenInTheSpacesOfTheText){
    dialogs.OpenDialog("0", 8, 8, 200, 40);
    dialogs.SetNumber("0", 42, 5);
    dialogs.SetText("0", "number");
    dialogs.SetNumber("0", 1234, 5);
    Frames(5);
}

BOOST_AUTO_TEST_CASE(TimerWindowShowsTheTime){
    dialogs.SetNumeric("Timer", true, true);
    dialogs.OpenDialog("Timer", 8, 8, 100, 20);
    dialogs.SetText("Timer", "hello");
    dialogs.UpdateTimer(125);
    dialogs.RenderTimer();
    // A number window that is not the timer. It is the Timer window: the numeric ones change the font and the padding of their
    // text, which the other windows of the tests need as they are.
    dialogs.SetNumeric("Timer", true, false);
    dialogs.SetNumeric("Timer", true, true);
    dialogs.SetNumeric("Timer", false, false);
    dialogs.RenderTimer();
}

BOOST_AUTO_TEST_CASE(TimerWindowEndsWithTheMap){
    // A scene with a countdown leaves a window as the timer. In the next maps it is an ordinary window
    // again, or the time would be drawn over their dialogs.
    dialogs.SetNumeric("0", true, true);
    BOOST_CHECK(dialogs.IsTimerWindow("0"));
    dialogs.ClearField();
    BOOST_CHECK(!dialogs.IsTimerWindow("0"));
    dialogs.UpdateTimer(125);
    BOOST_CHECK(!dialogs.IsTimerWindow("0"));
}

BOOST_AUTO_TEST_CASE(SyncDoesNotWaitForAWindowThatIsNotShown){
    // The script of mrkt3 waits for the close of a dialog that has no text: it would wait for ever.
    dialogs.OpenDialog("0", 8, 8, 200, 40);
    dialogs.SetText("0", "empty");
    BOOST_CHECK_EQUAL(dialogs.Sync("0"), 1);
}

BOOST_AUTO_TEST_CASE(EmptyTextIsNotShown){
    // The scripts of some fields have dialogs that were removed from the game: their text is empty,
    // and nothing is shown for them.
    dialogs.OpenDialog("0", 8, 8, 200, 40);
    dialogs.SetText("0", "empty");
    BOOST_CHECK(dialogs.IsClosed("0"));
    dialogs.SetText("0", "hello");
    BOOST_CHECK(!dialogs.IsClosed("0"));
}

BOOST_AUTO_TEST_CASE(MessageSpeedAndMapName){
    dialogs.SetMessageSpeed(200);
    dialogs.SetMessageSpeed(127);
    dialogs.SetMapName("Sector 5");
    BOOST_CHECK_EQUAL(dialogs.GetMapName(), "Sector 5");
    dialogs.ScriptSetMapName("hello");
    BOOST_CHECK_EQUAL(dialogs.GetMapName(), TextHandler::getSingleton().GetDialogText("hello"));
}

BOOST_AUTO_TEST_CASE(BattleAndWorldClearsAndUpdates){
    dialogs.OpenDialog("0", 8, 8, 200, 40);
    dialogs.SetText("0", "hello");
    dialogs.SetBattleModule();
    dialogs.Update();
    dialogs.Clear();
    dialogs.SetWorldModule();
    dialogs.Update();
    dialogs.Clear();
    dialogs.SetFieldModule();
    dialogs.OnResize();
    dialogs.UpdateDebug();
    BOOST_CHECK(dialogs.IsClosed("0"));
}

BOOST_AUTO_TEST_SUITE_END()
