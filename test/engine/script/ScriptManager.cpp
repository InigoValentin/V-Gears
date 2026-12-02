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

namespace{

    std::vector<std::string>& recorded = EngineHost::Recorded();

    ScriptManager& Scripts(){return *EngineHost::Get().scripts;}

    // Defines the scripts of a system entity and adds it.
    void Define(const std::string& name, const std::string& functions){
        ScriptManager& manager = Scripts();
        manager.RunString("System." + name + " = {" + functions + "}");
        manager.AddEntity(ScriptManager::SYSTEM, name, nullptr);
    }

    void Update(int times = 1){
        for (int i = 0; i < times; ++ i) Scripts().Update(ScriptManager::SYSTEM);
    }

    typedef std::vector<std::string> List;

}

BOOST_AUTO_TEST_CASE(TestScriptManagerRunsLuaAndLetsItTalkBack){
    recorded.clear();
    Scripts().RunString("record(40 + 2)");
    BOOST_REQUIRE_EQUAL(recorded.size(), 1u);
    BOOST_CHECK_EQUAL(recorded[0], "42");
    // A mistake in the Lua is logged, and the manager goes on.
    Scripts().RunString("this is not lua");
    Scripts().RunString("record(1)");
    BOOST_CHECK_EQUAL(recorded.size(), 2u);
}

BOOST_AUTO_TEST_CASE(TestScriptManagerEvaluatesNumbers){
    BOOST_CHECK_CLOSE(Scripts().EvaluateNumber("2 * 3 + 1", -1.0f), 7.0f, 0.001);
    BOOST_CHECK_CLOSE(Scripts().EvaluateNumber("1 / 4", -1.0f), 0.25f, 0.001);
    // What isn't a number, or has an error, gives the default.
    BOOST_CHECK_EQUAL(Scripts().EvaluateNumber("\"text\"", -1.0f), -1.0f);
    BOOST_CHECK_EQUAL(Scripts().EvaluateNumber("nonsense(", 5.0f), 5.0f);
}

BOOST_AUTO_TEST_CASE(TestScriptManagerOnStartRunsOnceAndOnUpdateEveryCycle){
    recorded.clear();
    Define("StartUpdate", "on_start = function(self) record('start') return 0 end, "
      "on_update = function(self) record('update') return 0 end");
    // The scripts of an entity run one in each cycle: first on_start, that ends, then on_update that never does.
    Update(4);
    BOOST_CHECK((recorded == List{"start", "update", "update", "update"}));
    Scripts().RemoveEntity(ScriptManager::SYSTEM, "StartUpdate");
}

BOOST_AUTO_TEST_CASE(TestScriptManagerRequestsRunInOrderOfPriority){
    recorded.clear();
    Define("Priorities", "a = function(self) record('a') end, b = function(self) record('b') end, "
      "c = function(self) record('c') end");
    // A lower number goes first, and the same priority goes in the order of the requests.
    Scripts().RunString("script:request(Script.SYSTEM, 'Priorities', 'b', 5)");
    Scripts().RunString("script:request(Script.SYSTEM, 'Priorities', 'a', 3)");
    Scripts().RunString("script:request(Script.SYSTEM, 'Priorities', 'c', 5)");
    Update(3);
    BOOST_CHECK((recorded == List{"a", "b", "c"}));
    Scripts().RemoveEntity(ScriptManager::SYSTEM, "Priorities");
}

BOOST_AUTO_TEST_CASE(TestScriptManagerFinishedScriptsDoNotRunAgain){
    recorded.clear();
    Define("Once", "work = function(self) record('work') return 0 end");
    Scripts().ScriptRequest(ScriptManager::SYSTEM, "Once", "work", 1);
    Update(3);
    BOOST_CHECK((recorded == List{"work"}));
    Scripts().RemoveEntity(ScriptManager::SYSTEM, "Once");
}

BOOST_AUTO_TEST_CASE(TestScriptManagerScriptThatYieldsWithoutWaitingGoesOnInTheSameCycleForTheNext){
    recorded.clear();
    // wait(0) gives control back but doesn't wait: the next script of the entity runs in the same cycle.
    Define("Yields", "first = function(self) record('f1') script:wait(0) record('f2') end, "
      "second = function(self) record('s') end");
    Scripts().ScriptRequest(ScriptManager::SYSTEM, "Yields", "first", 1);
    Scripts().ScriptRequest(ScriptManager::SYSTEM, "Yields", "second", 2);
    Update(1);
    BOOST_CHECK((recorded == List{"f1", "s"}));
    Update(1);
    BOOST_CHECK((recorded == List{"f1", "s", "f2"}));
    Scripts().RemoveEntity(ScriptManager::SYSTEM, "Yields");
}

BOOST_AUTO_TEST_CASE(TestScriptManagerWaitsTheSecondsOfTheGameTimer){
    recorded.clear();
    Define("Waits", "slow = function(self) record('before') script:wait(1) record('after') end");
    Scripts().ScriptRequest(ScriptManager::SYSTEM, "Waits", "slow", 1);
    Timer::getSingleton().AddTime(0.4f);
    Update(1);
    BOOST_CHECK((recorded == List{"before"}));
    // 0.4 and 0.4 are not enough, the third one gets to the second.
    Timer::getSingleton().AddTime(0.4f);
    Update(2);
    BOOST_CHECK((recorded == List{"before"}));
    Update(1);
    BOOST_CHECK((recorded == List{"before"}));
    // The wait is over: the script continues in the next cycle.
    Update(1);
    BOOST_CHECK((recorded == List{"before", "after"}));
    Scripts().RemoveEntity(ScriptManager::SYSTEM, "Waits");
}

BOOST_AUTO_TEST_CASE(TestScriptManagerRequestOfAScriptThatDoesNotExistIsIgnored){
    recorded.clear();
    Define("Missing", "real = function(self) record('real') end");
    Scripts().ScriptRequest(ScriptManager::SYSTEM, "Missing", "nothing", 1);
    Scripts().ScriptRequest(ScriptManager::SYSTEM, "NoSuchEntity", "real", 1);
    Update(2);
    BOOST_CHECK(recorded.empty());
    Scripts().RemoveEntity(ScriptManager::SYSTEM, "Missing");
}

BOOST_AUTO_TEST_CASE(TestScriptManagerAnErrorInAScriptEndsItAndTheRestGoOn){
    recorded.clear();
    Define("Errors", "bad = function(self) record('bad') error('boom') end, "
      "good = function(self) record('good') end");
    Scripts().ScriptRequest(ScriptManager::SYSTEM, "Errors", "bad", 1);
    Scripts().ScriptRequest(ScriptManager::SYSTEM, "Errors", "good", 2);
    Update(4);
    BOOST_CHECK((recorded == List{"bad", "good"}));
    Scripts().RemoveEntity(ScriptManager::SYSTEM, "Errors");
}

BOOST_AUTO_TEST_CASE(TestScriptManagerScriptThatWaitsForAnotherToEnd){
    recorded.clear();
    Define("Caller", "go = function(self) record('c1') script:request_end_sync(Script.SYSTEM, 'Callee', 'work', 1) record('c2') end");
    Define("Callee", "work = function(self) record('w') end");
    Scripts().ScriptRequest(ScriptManager::SYSTEM, "Caller", "go", 1);
    Update(1);
    BOOST_CHECK((recorded == List{"c1", "w"}));
    Update(1);
    BOOST_CHECK((recorded == List{"c1", "w", "c2"}));
    Scripts().RemoveEntity(ScriptManager::SYSTEM, "Caller");
    Scripts().RemoveEntity(ScriptManager::SYSTEM, "Callee");
}

BOOST_AUTO_TEST_CASE(TestScriptManagerRemovedEntitiesDoNotRun){
    recorded.clear();
    Define("Removed", "on_update = function(self) record('u') end");
    Update(1);
    BOOST_CHECK_EQUAL(recorded.size(), 1u);
    Scripts().RemoveEntity(ScriptManager::SYSTEM, "Removed");
    Update(2);
    BOOST_CHECK_EQUAL(recorded.size(), 1u);
    // Removing it again is nothing.
    Scripts().RemoveEntity(ScriptManager::SYSTEM, "Removed");
}

BOOST_AUTO_TEST_CASE(TestScriptManagerAnEntityThatIsAddedTwiceIsKeptOnce){
    recorded.clear();
    Define("Twice", "on_update = function(self) record('u') end");
    Scripts().AddEntity(ScriptManager::SYSTEM, "Twice", nullptr);
    Update(1);
    BOOST_CHECK_EQUAL(recorded.size(), 1u);
    Scripts().RemoveEntity(ScriptManager::SYSTEM, "Twice");
}

BOOST_AUTO_TEST_CASE(TestScriptManagerEntityWithoutATableIsNotAdded){
    recorded.clear();
    Scripts().AddEntity(ScriptManager::SYSTEM, "NoTable", nullptr);
    Scripts().ScriptRequest(ScriptManager::SYSTEM, "NoTable", "x", 1);
    Update(1);
    BOOST_CHECK(recorded.empty());
}

BOOST_AUTO_TEST_CASE(TestScriptManagerCurrentScriptIdIsTheOneThatRuns){
    recorded.clear();
    Define("Who", "ask = function(self) record(tostring(1)) end");
    Scripts().ScriptRequest(ScriptManager::SYSTEM, "Who", "ask", 1);
    Update(1);
    BOOST_CHECK_EQUAL(Scripts().GetCurrentScriptId().entity, "Who");
    BOOST_CHECK_EQUAL(Scripts().GetCurrentScriptId().function, "ask");
    Scripts().RemoveEntity(ScriptManager::SYSTEM, "Who");
}
