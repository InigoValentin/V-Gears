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

#include <OgreStringVector.h>
#include <boost/filesystem.hpp>
#include <boost/test/unit_test.hpp>
#include <fstream>
#include <memory>
#include "CommandHandler.h"
#include "TempFile.h"
#include "TestLog.h"
#include "engine/GameState.h"
#include "engine/config/ConfigCmdHandler.h"
#include "engine/config/ConfigFile.h"

namespace{

    // What the commands of the tests were called with.
    std::vector<Ogre::StringVector> calls;

    void Record(const Ogre::StringVector& params){calls.push_back(params);}

    void Complete(Ogre::StringVector& options){options.push_back("one");}

    // The handler is a singleton that registers the commands of the game: it is shared with the other tests.
    ConfigCmdHandler& Handler(){
        ConfigCmdHandler& handler = CommandHandler::Get();
        if (handler.Find("test_record") == nullptr){
            handler.AddCommand("test_record", "Records its parameters", "[params]", Record, Complete);
        }
        return handler;
    }

    void Run(const std::string& content){
        TempFile file(content, ".cfg");
        calls.clear();
        ConfigFile().Execute(file.Path());
    }

}

BOOST_AUTO_TEST_CASE(TestConfigCmdHandlerHasTheCommandsOfTheGame){
    ConfigCmdHandler& handler = Handler();
    for (const char* name : {"quit", "echo", "set", "toggle", "increment", "map", "shop", "phs", "fade", "nfade"}){
        BOOST_CHECK_MESSAGE(handler.Find(name) != nullptr, name);
    }
    BOOST_CHECK(handler.Find("not_a_command") == nullptr);
    BOOST_CHECK(handler.Find("") == nullptr);
    BOOST_CHECK(handler.GetConfigCmdNumber() >= 15);
}

BOOST_AUTO_TEST_CASE(TestConfigCmdKeepsWhatItWasRegisteredWith){
    ConfigCmd* command = Handler().Find("test_record");
    BOOST_REQUIRE(command != nullptr);
    BOOST_CHECK_EQUAL(command->GetName(), "test_record");
    BOOST_CHECK_EQUAL(command->GetDescription(), "Records its parameters");
    BOOST_CHECK(command->GetHandler() == &Record);
    BOOST_CHECK(command->GetCompletion() == &Complete);
    Ogre::StringVector options;
    command->GetCompletion()(options);
    BOOST_REQUIRE_EQUAL(options.size(), 1u);
    BOOST_CHECK_EQUAL(options[0], "one");
}

BOOST_AUTO_TEST_CASE(TestConfigCmdHandlerListsTheCommandsByIndex){
    ConfigCmdHandler& handler = Handler();
    const int count = handler.GetConfigCmdNumber();
    BOOST_REQUIRE(count > 0);
    for (int i = 0; i < count; ++ i) BOOST_CHECK(handler.GetConfigCmd(i) != nullptr);
    BOOST_CHECK(handler.GetConfigCmd(count) == nullptr);
    BOOST_CHECK(handler.GetConfigCmd(100000) == nullptr);
}

BOOST_AUTO_TEST_CASE(TestConfigFileRunsEveryLine){
    Handler();
    Run("test_record a b\ntest_record\n\ntest_record \"two words\" last\n");
    BOOST_REQUIRE_EQUAL(calls.size(), 3u);
    BOOST_REQUIRE_EQUAL(calls[0].size(), 3u);
    BOOST_CHECK_EQUAL(calls[0][0], "test_record");
    BOOST_CHECK_EQUAL(calls[0][2], "b");
    BOOST_CHECK_EQUAL(calls[1].size(), 1u);
    // Quotes keep the spaces of a parameter.
    BOOST_REQUIRE_EQUAL(calls[2].size(), 3u);
    BOOST_CHECK_EQUAL(calls[2][1], "two words");
}

BOOST_AUTO_TEST_CASE(TestConfigFileLastLineNeedsNoNewline){
    Handler();
    Run("test_record first\ntest_record last");
    BOOST_REQUIRE_EQUAL(calls.size(), 2u);
    BOOST_CHECK_EQUAL(calls[1][1], "last");
}

BOOST_AUTO_TEST_CASE(TestConfigFileWindowsLineEndings){
    Handler();
    Run("test_record a\r\ntest_record b\r\n");
    BOOST_REQUIRE_EQUAL(calls.size(), 2u);
    BOOST_CHECK_EQUAL(calls[0][1], "a");
    BOOST_CHECK_EQUAL(calls[1][1], "b");
}

BOOST_AUTO_TEST_CASE(TestConfigFileUnknownCommandsAreSkippedAndTheRestRuns){
    Handler();
    Run("test_record before\nnot_a_command with params\ntest_record after\n");
    BOOST_REQUIRE_EQUAL(calls.size(), 2u);
    BOOST_CHECK_EQUAL(calls[0][1], "before");
    BOOST_CHECK_EQUAL(calls[1][1], "after");
}

BOOST_AUTO_TEST_CASE(TestConfigFileEmptyOrMissingFilesDoNothing){
    Handler();
    Run("");
    BOOST_CHECK(calls.empty());
    Run("\n\n\n");
    BOOST_CHECK(calls.empty());
    calls.clear();
    ConfigFile().Execute("/this/file/does/not/exist.cfg");
    BOOST_CHECK(calls.empty());
}

BOOST_AUTO_TEST_CASE(TestConfigFileNonAsciiCharactersAreDropped){
    Handler();
    std::string text = "test_record caf";
    text += static_cast<char>(0xC3);
    text += static_cast<char>(0xA9);
    text += "\n";
    Run(text);
    BOOST_REQUIRE_EQUAL(calls.size(), 1u);
    BOOST_CHECK_EQUAL(calls[0][1], "caf");
}

BOOST_AUTO_TEST_CASE(TestConfigFileQuitCommandEndsTheApplication){
    Handler();
    const VGears::GAME_STATE previous = VGears::g_ApplicationState;
    Run("quit\n");
    BOOST_CHECK_EQUAL(int(VGears::g_ApplicationState), int(VGears::G_EXIT));
    VGears::g_ApplicationState = previous;
}
