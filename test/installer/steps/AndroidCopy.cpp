/*
 * Copyright (C) 2026 The V-Gears Team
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
#include <boost/filesystem.hpp>
#include <fstream>
#include "installer/steps/AndroidCopy.h"

namespace fs = boost::filesystem;

BOOST_AUTO_TEST_SUITE(AndroidCopyTests)

BOOST_AUTO_TEST_CASE(ParsesTheListOfDevices){
    const auto devices = AndroidCopy::ParseDevices(
      "* daemon not running; starting now at tcp:5037\n* daemon started successfully\nList of devices attached\n"
      "48fc8ec0               device usb:1-1 product:x model:Pixel_7 device:y transport_id:1\n"
      "0123456789ABCDEF       unauthorized usb:1-2 transport_id:2\n\n"
    );
    BOOST_REQUIRE_EQUAL(devices.size(), 2u);
    BOOST_CHECK_EQUAL(devices[0].serial, "48fc8ec0");
    BOOST_CHECK(devices[0].Ready());
    BOOST_CHECK_EQUAL(devices[0].model, "Pixel 7");
    BOOST_CHECK_EQUAL(devices[0].Label(), "Pixel 7 (48fc8ec0)");
    BOOST_CHECK(!devices[1].Ready());
    BOOST_CHECK_EQUAL(devices[1].state, "unauthorized");
    BOOST_CHECK(AndroidCopy::ParseDevices("List of devices attached\n\n").empty());
}

BOOST_AUTO_TEST_CASE(FindsTheInstalledApps){
    // The release name is the start of the debug one: only whole names count.
    BOOST_CHECK(AndroidCopy::ParseInstalledPackages("package:com.inigovalentin.vgears.debug\n").size() == 1);
    BOOST_CHECK_EQUAL(
      AndroidCopy::ParseInstalledPackages("package:com.inigovalentin.vgears.debug\npackage:com.inigovalentin.vgears\n")[0],
      "com.inigovalentin.vgears"
    );
    BOOST_CHECK(AndroidCopy::ParseInstalledPackages("").empty());
    BOOST_CHECK(AndroidCopy::ParseInstalledPackages("package:com.inigovalentin.vgearsx\n").empty());
    BOOST_CHECK_EQUAL(
      AndroidCopy::RemoteDirectory(AndroidCopy::DEBUG_PACKAGE),
      "/sdcard/Android/data/com.inigovalentin.vgears.debug/files"
    );
}

BOOST_AUTO_TEST_CASE(ListsWhatIsCopied){
    const fs::path root = fs::temp_directory_path() / fs::unique_path("vgears-android-%%%%%%");
    fs::create_directories(root / "engine");
    fs::create_directories(root / "game" / "field");
    fs::create_directories(root / "game" / "audio");
    fs::create_directories(root / "user");
    fs::create_directories(root / "data" / "engine" / "rtshaderlib");
    std::ofstream(( root / "engine" / "a.txt").string()) << "12345";
    std::ofstream(( root / "game" / "field" / "b.bin").string()) << "123";
    std::ofstream(( root / "plugins.cfg").string()) << "x";
    std::ofstream(( root / "user" / "config.cfg").string()) << "x";

    auto items = AndroidCopy::ListItems(root.string(), (root / "data").string(), true);
    std::vector<std::string> targets;
    for (const auto& item : items) targets.push_back(item.target);
    const std::vector<std::string> expected{
      "engine", "engine/rtshaderlib", "game/audio", "game/field", "user", "plugins.cfg"
    };
    BOOST_CHECK_EQUAL_COLLECTIONS(targets.begin(), targets.end(), expected.begin(), expected.end());
    BOOST_CHECK_EQUAL(AndroidCopy::TotalBytes(items), 5u + 3u + 1u + 1u);
    items = AndroidCopy::ListItems(root.string(), "", false);
    for (const auto& item : items) BOOST_CHECK(item.target != "user" && item.target != "engine/rtshaderlib");

    const auto push = AndroidCopy::PushArguments("S", items[0]);
    BOOST_CHECK_EQUAL(push[3], (root / "engine").string() + "/.");
    BOOST_CHECK_EQUAL(push[4], AndroidCopy::RemoteDirectory() + "/engine");
    const auto prepare = AndroidCopy::PrepareArguments("S", items[0]);
    BOOST_CHECK(prepare[3].find("rm -rf") == 0);
    // A file only makes its folder.
    for (const auto& item : items) if (item.target == "plugins.cfg"){
        BOOST_CHECK_EQUAL(AndroidCopy::PrepareArguments("S", item)[3], "mkdir -p '" + AndroidCopy::RemoteDirectory() + "'");
    }
    const auto permissions = AndroidCopy::PermissionArguments("S", items);
    // The folder of game/audio and game/field is opened too, not recursively.
    BOOST_CHECK(permissions[3].find("chmod 777 '" + AndroidCopy::RemoteDirectory() + "/game' && chmod -R 777 '") == 0);
    BOOST_CHECK(permissions[3].find("chmod -R 777 '" + AndroidCopy::RemoteDirectory() + "/engine'") != std::string::npos);
    BOOST_CHECK(permissions[3].find("/plugins.cfg'") != std::string::npos);
    fs::remove_all(root);
}

BOOST_AUTO_TEST_CASE(SearchesTheSdkFolders){
    const auto directories = AndroidCopy::AdbDirectories("/home/x", "/opt/sdk");
    BOOST_CHECK_EQUAL(directories.front(), "/opt/sdk/platform-tools");
    BOOST_CHECK(AndroidCopy::AdbDirectories("", "").empty());
}

BOOST_AUTO_TEST_SUITE_END()
