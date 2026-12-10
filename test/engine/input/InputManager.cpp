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
#include "engine/config/ConfigCmdHandler.h"
#include "engine/input/InputManager.h"
#include "engine/ui/Console.h"

namespace{

    // The input manager and the console are shared by all the tests: each one starts with no button pressed, no events
    // waiting and the console hidden.
    struct Fixture{

        Fixture(): host(EngineHost::Get()), input(*host.input){
            host.console->SetToHide();
            host.timer->AddTime(1.0f);
            host.console->Update();
            input.Reset();
            Events();
        }

        // The keys of the game events are the ones of the game for the tests that come next: the ones that this one made
        // are removed, and the ones that it changed are restored.
        ~Fixture(){
            for (const char* event : {"Jump", "Combo", "Quiet", "Fire", "Remembered", "Bound", "Run"}) input.ScriptSetGameEventKeys(event, "");
            input.ScriptSetGameEventKeys("Up", "Up");
            input.ScriptSetGameEventKeys("Down", "Down");
            input.ScriptSetGameEventKeys("Left", "Left");
            input.ScriptSetGameEventKeys("Right", "Right");
            input.Reset();
            Events();
        }

        InputEventArray Events(){
            InputEventArray events;
            input.GetInputEvents(events);
            return events;
        }

        // The number of events of a type, and the ones with an event name.
        static int Count(const InputEventArray& events, const VGears::EventType type){
            int count = 0;
            for (const VGears::Event& event : events) count += (event.type == type);
            return count;
        }

        static int Named(const InputEventArray& events, const std::string& name, const VGears::EventType type){
            int count = 0;
            for (const VGears::Event& event : events) count += (event.type == type && event.event == name);
            return count;
        }

        EngineHost::Host& host;
        InputManager& input;
    };

}

BOOST_FIXTURE_TEST_SUITE(TestInputManager, Fixture)

BOOST_AUTO_TEST_CASE(PressingAndReleasingAButtonMakesEvents){
    BOOST_CHECK(!input.IsButtonPressed(OIS::KC_A));
    input.ButtonPressed(OIS::KC_A, 'a', true);
    BOOST_CHECK(input.IsButtonPressed(OIS::KC_A));
    // Pressing it again while it is down is not a new press.
    input.ButtonPressed(OIS::KC_A, 'a', true);
    InputEventArray events = Events();
    BOOST_CHECK_EQUAL(Count(events, VGears::ET_KEY_PRESS), 1);
    BOOST_CHECK_EQUAL(events[0].param1, static_cast<float>(OIS::KC_A));
    BOOST_CHECK_EQUAL(events[0].param2, static_cast<float>('a'));
    input.ButtonPressed(OIS::KC_A, 'a', false);
    BOOST_CHECK(!input.IsButtonPressed(OIS::KC_A));
    BOOST_CHECK_EQUAL(Count(Events(), VGears::ET_KEY_RELEASE), 1);
}

BOOST_AUTO_TEST_CASE(HeldButtonsRepeat){
    input.ButtonPressed(OIS::KC_B, 'b', true);
    Events();
    // Every update repeats the key, and after half a second it waits for the repeat.
    host.timer->AddTime(0.1f);
    input.Update();
    InputEventArray events = Events();
    BOOST_CHECK_EQUAL(Count(events, VGears::ET_KEY_REPEAT), 1);
    BOOST_CHECK_EQUAL(Count(events, VGears::ET_KEY_REPEAT_WAIT), 0);
    host.timer->AddTime(0.5f);
    input.Update();
    events = Events();
    BOOST_CHECK_EQUAL(Count(events, VGears::ET_KEY_REPEAT_WAIT), 1);
    // Then it is every 0.05 seconds.
    host.timer->AddTime(0.06f);
    input.Update();
    BOOST_CHECK_EQUAL(Count(Events(), VGears::ET_KEY_REPEAT_WAIT), 1);
    host.timer->AddTime(0.01f);
    input.Update();
    BOOST_CHECK_EQUAL(Count(Events(), VGears::ET_KEY_REPEAT_WAIT), 0);
}

BOOST_AUTO_TEST_CASE(MouseEvents){
    input.MousePressed(1, true);
    input.MousePressed(1, false);
    input.MouseMoved(10, 20);
    input.MouseScrolled(-1);
    InputEventArray events = Events();
    BOOST_REQUIRE_EQUAL(events.size(), 4u);
    BOOST_CHECK(events[0].type == VGears::ET_KEY_PRESS);
    BOOST_CHECK(events[1].type == VGears::ET_KEY_RELEASE);
    BOOST_CHECK(events[2].type == VGears::ET_MOUSE_MOVE);
    BOOST_CHECK_EQUAL(events[2].param1, 10.0f);
    BOOST_CHECK_EQUAL(events[2].param2, 20.0f);
    BOOST_CHECK(events[3].type == VGears::ET_MOUSE_SCROLL);
    BOOST_CHECK_EQUAL(events[3].param1, -1.0f);
    BOOST_CHECK(Events().empty());
}

BOOST_AUTO_TEST_CASE(GameEventsAreMadeByTheirKeys){
    input.BindGameEvent("Jump", ButtonList{OIS::KC_SPACE});
    input.BindGameEvent("Combo", ButtonList{OIS::KC_LMENU, OIS::KC_SPACE});
    input.ButtonPressed(OIS::KC_SPACE, ' ', true);
    InputEventArray events = Events();
    BOOST_CHECK_EQUAL(Named(events, "Jump", VGears::ET_KEY_PRESS), 1);
    BOOST_CHECK_EQUAL(Named(events, "Combo", VGears::ET_KEY_PRESS), 0);
    BOOST_CHECK(input.IsGameEventPressed("Jump"));
    BOOST_CHECK(!input.IsGameEventPressed("Combo"));
    input.ButtonPressed(OIS::KC_SPACE, ' ', false);
    BOOST_CHECK_EQUAL(Named(Events(), "Jump", VGears::ET_KEY_RELEASE), 1);
    // With the first key down, the combination wins over the single key.
    input.ButtonPressed(OIS::KC_LMENU, 0, true);
    Events();
    input.ButtonPressed(OIS::KC_SPACE, ' ', true);
    events = Events();
    BOOST_CHECK_EQUAL(Named(events, "Combo", VGears::ET_KEY_PRESS), 1);
    BOOST_CHECK_EQUAL(Named(events, "Jump", VGears::ET_KEY_PRESS), 0);
    BOOST_CHECK(input.IsGameEventPressed("Combo"));
    input.Update();
    events = Events();
    // Both keys of the combination repeat it.
    BOOST_CHECK_EQUAL(Named(events, "Combo", VGears::ET_KEY_REPEAT), 2);
}

BOOST_AUTO_TEST_CASE(GameEventsAreNotMadeWhileTheConsoleIsOpen){
    input.BindGameEvent("Quiet", ButtonList{OIS::KC_Q});
    host.console->SetToVisible();
    input.ButtonPressed(OIS::KC_Q, 'q', true);
    BOOST_CHECK_EQUAL(Named(Events(), "Quiet", VGears::ET_KEY_PRESS), 0);
    BOOST_CHECK(!input.IsGameEventPressed("Quiet"));
    // Hiding takes a frame: the console is still visible (and the keys ignored) for the tests that come next until it is updated.
    host.console->SetToHide();
    host.timer->AddTime(1.0f);
    host.console->Update();
}

BOOST_AUTO_TEST_CASE(KeysOfAGameEventCanBeReplacedAndRead){
    input.ScriptSetGameEventKeys("Fire", "F, LAlt+Z");
    BOOST_CHECK_EQUAL(input.ScriptGetGameEventKeys("Fire"), "F,LAlt+Z");
    input.ScriptSetGameEventKeys("Fire", "G");
    BOOST_CHECK_EQUAL(input.ScriptGetGameEventKeys("Fire"), "G");
    // A name of a key that does not exist is not bound, and an empty one neither.
    input.ScriptSetGameEventKeys("Fire", "NotAKey, ,H");
    BOOST_CHECK_EQUAL(input.ScriptGetGameEventKeys("Fire"), "H");
    BOOST_CHECK_EQUAL(input.ScriptGetGameEventKeys("Nothing"), "");
}

BOOST_AUTO_TEST_CASE(KeysOfTheDebugToolsCanNotBeGameControls){
    input.ScriptSetGameEventKeys("Kept", "M");
    // With no valid combination, the event keeps its keys.
    input.ScriptSetGameEventKeys("Kept", "F5, LShift+A, RCtrl");
    BOOST_CHECK_EQUAL(input.ScriptGetGameEventKeys("Kept"), "M");
    // The valid ones are used and the reserved ones dropped.
    input.ScriptSetGameEventKeys("Kept", "LCtrl+Z, N");
    BOOST_CHECK_EQUAL(input.ScriptGetGameEventKeys("Kept"), "N");
    input.BindGameEvent("Reserved", ButtonList{OIS::KC_F1});
    BOOST_CHECK_EQUAL(input.ScriptGetGameEventKeys("Reserved"), "");
    // The key capture reports them as unknown, so the script asks again.
    input.ScriptCaptureNextKey();
    input.ButtonPressed(OIS::KC_LSHIFT, 0, true);
    InputEventArray events = Events();
    BOOST_REQUIRE_EQUAL(events.size(), 1u);
    BOOST_CHECK_EQUAL(events[0].param1, static_cast<float>(OIS::KC_UNASSIGNED));
}

BOOST_AUTO_TEST_CASE(DefaultKeysCanBeRememberedAndRestored){
    input.EnsureDefaultGameEvents();
    BOOST_CHECK(!input.ScriptGetGameEventKeys("Up").empty());
    BOOST_CHECK(!input.ScriptGetGameEventKeys("Left").empty());
    // The configurations of older installs have no L2 and R2.
    BOOST_CHECK(!input.ScriptGetGameEventKeys("L2").empty());
    BOOST_CHECK(!input.ScriptGetGameEventKeys("R2").empty());
    input.ScriptSetGameEventKeys("Left", "J");
    input.EnsureDefaultGameEvents();
    BOOST_CHECK_EQUAL(input.ScriptGetGameEventKeys("Left"), "J");
    input.ScriptSetGameEventKeys("Remembered", "K");
    input.SnapshotDefaultGameEvents();
    input.ScriptSetGameEventKeys("Remembered", "L");
    BOOST_CHECK_EQUAL(input.ScriptGetDefaultGameEventKeys("Remembered"), "K");
    BOOST_CHECK_EQUAL(input.ScriptGetDefaultGameEventKeys("Nothing"), "");
}

BOOST_AUTO_TEST_CASE(NextKeyCanBeCaptured){
    input.ScriptCaptureNextKey();
    input.ButtonPressed(OIS::KC_X, 'x', true);
    InputEventArray events = Events();
    BOOST_REQUIRE_EQUAL(events.size(), 1u);
    BOOST_CHECK_EQUAL(events[0].event, "KEY_CAPTURE");
    BOOST_CHECK_EQUAL(events[0].param1, static_cast<float>(OIS::KC_X));
    // The key was not really pressed, and the next one is a normal one.
    BOOST_CHECK(!input.IsButtonPressed(OIS::KC_X));
    input.ButtonPressed(OIS::KC_X, 'x', true);
    BOOST_CHECK(input.IsButtonPressed(OIS::KC_X));
}

BOOST_AUTO_TEST_CASE(ConsoleCommandsBindKeys){
    ConfigCmdHandler& commands = ConfigCmdHandler::getSingleton();
    BOOST_REQUIRE(commands.Find("bind") != nullptr);
    BOOST_REQUIRE(commands.Find("bind_game_event") != nullptr);
    BOOST_REQUIRE(commands.Find("set_game_event_keys") != nullptr);
    // Wrong number of parameters: the usage is written.
    commands.Find("bind")->GetHandler()({"bind"});
    commands.Find("bind_game_event")->GetHandler()({"bind_game_event"});
    commands.Find("set_game_event_keys")->GetHandler()({"set_game_event_keys"});
    commands.Find("set_game_event_keys")->GetHandler()({"set_game_event_keys", "Bound", "M"});
    BOOST_CHECK_EQUAL(input.ScriptGetGameEventKeys("Bound"), "M");
    commands.Find("bind_game_event")->GetHandler()({"bind_game_event", "N", "Bound"});
    commands.Find("bind_game_event")->GetHandler()({"bind_game_event", "WrongKey", "Bound"});
    BOOST_CHECK_EQUAL(input.ScriptGetGameEventKeys("Bound"), "M,N");
    // A key that runs a command: the one that sets the keys of an event.
    commands.Find("bind")->GetHandler()({"bind", "P", "set_game_event_keys Run O"});
    commands.Find("bind")->GetHandler()({"bind", "I", "no_such_command"});
    commands.Find("bind")->GetHandler()({"bind", "WrongKey", "set_game_event_keys Run O"});
    input.ButtonPressed(OIS::KC_P, 'p', true);
    BOOST_CHECK_EQUAL(input.ScriptGetGameEventKeys("Run"), "O");
}

BOOST_AUTO_TEST_CASE(OtherManagerFunctionsDoNothing){
    input.Input(VGears::Event());
    input.UpdateDebug();
    input.OnResize();
    input.ClearField();
    input.ClearBattle();
    input.ClearWorld();
    input.SetBattleModule();
    input.Update();
    input.SetWorldModule();
    input.Update();
    input.SetFieldModule();
    input.Update();
}

BOOST_AUTO_TEST_SUITE_END()
