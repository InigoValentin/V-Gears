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
#include "engine/entity/EntityManager.h"

namespace{

    void Run(const std::string& name, Ogre::StringVector params){
        EngineHost::Get();
        ConfigCmd* command = ConfigCmdHandler::getSingleton().Find(name);
        BOOST_REQUIRE_MESSAGE(command != nullptr, "command " + name);
        params.insert(params.begin(), name);
        command->GetHandler()(params);
    }

    std::string LuaValue(const std::string& expression){
        std::vector<std::string>& recorded = EngineHost::Recorded();
        recorded.clear();
        EngineHost::Get().scripts->RunString("record(tostring(" + expression + "))");
        return recorded.empty() ? "" : recorded[0];
    }

}

BOOST_AUTO_TEST_CASE(TestConsoleCommandsAreRegistered){
    EngineHost::Get();
    for (const char* name : {"quit", "echo", "config_var_list", "config_cmd_list", "set", "toggle", "increment", "set_log_level", "map", "shop", "phs",
      "resolution", "screenshot", "fade", "nfade"}){
        BOOST_CHECK_MESSAGE(ConfigCmdHandler::getSingleton().Find(name) != nullptr, name);
    }
}

BOOST_AUTO_TEST_CASE(TestConsoleCommandsEchoAndLists){
    Run("echo", {"hello", "world"});
    Run("echo", {});
    Run("config_cmd_list", {});
    Run("config_cmd_list", {"set"});
    Run("config_cmd_list", {"a", "b"});
}

BOOST_AUTO_TEST_CASE(TestConsoleCommandsLogLevel){
    Run("set_log_level", {});
    Run("set_log_level", {"1"});
    Run("set_log_level", {"2"});
    Run("set_log_level", {"3"});
    Run("set_log_level", {"9"});
    Run("set_log_level", {"text"});
}

BOOST_AUTO_TEST_CASE(TestConsoleCommandsShopOpensTheShopMenu){
    EngineHost::Get().scripts->RunString("UiContainer.ShopMenu = {show = function(self) record('shown ' .. tostring(self.shop_id)) end}");
    EngineHost::Recorded().clear();
    Run("shop", {"12"});
    BOOST_REQUIRE_EQUAL(EngineHost::Recorded().size(), 1u);
    BOOST_CHECK_EQUAL(EngineHost::Recorded()[0], "shown 12");
    EngineHost::Recorded().clear();
    Run("shop", {"nonsense"});
    BOOST_CHECK_EQUAL(EngineHost::Recorded()[0], "shown -1");
    Run("shop", {});
}

BOOST_AUTO_TEST_CASE(TestConsoleCommandsPhsEnablesAndDisablesCharacters){
    EngineHost::Get().scripts->RunString("Characters = {}; for id = 0, 8 do Characters[id] = {enabled = false} end");
    Run("phs", {"3"});
    BOOST_CHECK_EQUAL(LuaValue("Characters[3].enabled"), "true");
    BOOST_CHECK_EQUAL(LuaValue("Characters[4].enabled"), "false");
    Run("phs", {"3", "off"});
    BOOST_CHECK_EQUAL(LuaValue("Characters[3].enabled"), "false");
    Run("phs", {"all"});
    BOOST_CHECK_EQUAL(LuaValue("Characters[0].enabled and Characters[8].enabled"), "true");
    Run("phs", {"all", "0"});
    BOOST_CHECK_EQUAL(LuaValue("Characters[0].enabled or Characters[8].enabled"), "false");
    // Not a character: nothing changes.
    Run("phs", {"20"});
    Run("phs", {});
    Run("phs", {"1", "on", "extra"});
}

BOOST_AUTO_TEST_CASE(TestConsoleCommandsFades){
    Run("fade", {"1", "0", "0", "0", "10"});
    Run("nfade", {"0", "255", "255", "255", "30"});
    Run("fade", {});
    Run("nfade", {"1"});
}

BOOST_AUTO_TEST_CASE(TestConsoleCommandsMapCompletionWithoutMapsFile){
    ConfigCmd* map = ConfigCmdHandler::getSingleton().Find("map");
    BOOST_REQUIRE(map != nullptr);
    Run("map", {});
    Ogre::StringVector names;
    if (map->GetCompletion() != nullptr) map->GetCompletion()(names);
    BOOST_CHECK(names.empty());
}
