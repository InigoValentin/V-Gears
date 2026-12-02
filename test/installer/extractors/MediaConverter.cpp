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

#include <atomic>
#include <boost/test/unit_test.hpp>
#include "installer/extractors/MediaConverter.h"
#include "installer/steps/InstallLog.h"
#include "TestLog.h"

BOOST_AUTO_TEST_CASE(TestMediaConverterRunsTheJobsAndTheActionsOfTheOnesThatWork){
    TestLog::Ensure();
    MediaConverter converter;
    std::atomic<int> jobs(0);
    std::atomic<int> successes(0);
    for (int i = 0; i < 5; ++ i){
        converter.Run("sound " + std::to_string(i), [&jobs](std::string*){++ jobs; return true;}, [&successes](){++ successes;});
    }
    converter.Wait();
    BOOST_CHECK_EQUAL(jobs.load(), 5);
    BOOST_CHECK_EQUAL(successes.load(), 5);
}

BOOST_AUTO_TEST_CASE(TestMediaConverterJobsThatFailAreLoggedAndKeepTheOriginal){
    TestLog::Ensure();
    MediaConverter converter;
    const size_t warnings = InstallLog::Get().Count(InstallLog::WARNING);
    std::atomic<int> successes(0);
    converter.Run("a song", [](std::string* error){*error = "the tool failed"; return false;}, [&successes](){++ successes;});
    // A job without an action for its success.
    converter.Run("a sound", [](std::string*){return true;});
    converter.Wait();
    BOOST_CHECK_EQUAL(successes.load(), 0);
    BOOST_CHECK_EQUAL(InstallLog::Get().Count(InstallLog::WARNING), warnings + 1);
}

BOOST_AUTO_TEST_CASE(TestMediaConverterWaitingWithoutJobsDoesNothing){
    MediaConverter converter;
    converter.Wait();
}

BOOST_AUTO_TEST_CASE(TestMediaConverterToolsAreLookedForOnceAndTheirPathsAreKept){
    TestLog::Ensure();
    MediaConverter converter;
    const bool first = converter.ToolsReady(false);
    // The same answer the second time, without looking again.
    BOOST_CHECK_EQUAL(converter.ToolsReady(false), first);
    const bool with_timidity = converter.ToolsReady(true);
    BOOST_CHECK(!with_timidity || first);
    // A tool that can be used has a path.
    if (first) BOOST_CHECK(!converter.GetFfmpegPath().empty());
    if (with_timidity) BOOST_CHECK(!converter.GetTimidityPath().empty());
}
