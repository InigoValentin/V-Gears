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

#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "ExternalTools.h"

/**
 * What the installer needs to copy the installed game to an Android phone with adb (the Android Debug Bridge).
 *
 * The app reads its data from its own files folder, Android/data/com.inigovalentin.vgears/files/, which has the same layout as the
 * installation directory (engine, game, user, defaults and a few files), plus the shader library of the engine.
 */
namespace AndroidCopy{

    /**
     * Package name of the app.
     */
    const char* const PACKAGE = "com.inigovalentin.vgears";

    /**
     * Package name of the debug build, which can be installed next to the release one.
     */
    const char* const DEBUG_PACKAGE = "com.inigovalentin.vgears.debug";

    /**
     * Gets which of the packages of the app are installed, from the output of "pm list packages com.inigovalentin.vgears"
     * (lines like "package:com.inigovalentin.vgears"). The release one comes first.
     */
    std::vector<std::string> ParseInstalledPackages(const std::string& output);

    /**
     * Folder of the phone that the app reads its data from.
     *
     * @param package The package of the app: release or debug.
     */
    std::string RemoteDirectory(const std::string& package = PACKAGE);

    /**
     * A phone, as listed by "adb devices -l".
     */
    struct Device{

        /**
         * Serial number, which adb uses to choose it.
         */
        std::string serial;

        /**
         * "device" if it is ready, "unauthorized" if the phone hasn't accepted this computer, "offline"...
         */
        std::string state;

        /**
         * Model of the phone. Empty if adb doesn't tell it.
         */
        std::string model;

        /**
         * True if files can be copied to it.
         */
        bool Ready() const{return state == "device";}

        /**
         * Name for a list: the model and the serial.
         */
        std::string Label() const;
    };

    /**
     * Reads the output of "adb devices -l". The header and the messages of the adb server are skipped.
     */
    std::vector<Device> ParseDevices(const std::string& output);

    /**
     * Directories searched for adb before the PATH: the platform-tools folder of the Android SDK, where the variables
     * ANDROID_HOME and ANDROID_SDK_ROOT, and the usual places of each system, point.
     */
    std::vector<std::string> AdbDirectories(const std::string& home, const std::string& android_home);

    /**
     * Finds a working adb.
     */
    ExternalTools::Tool FindAdb(const ExternalTools::Environment& env = ExternalTools::Environment::FromSystem());

    /**
     * Something to copy: a folder (its content) or a file.
     */
    struct Item{

        /**
         * Path in this computer.
         */
        std::string source;

        /**
         * Path in the folder of the app, with '/'.
         */
        std::string target;

        /**
         * True if the target is replaced: what was there is removed before the copy.
         */
        bool replace = false;

        /**
         * Size in bytes, for the progress.
         */
        uint64_t bytes = 0;

        /**
         * True if source is a folder.
         */
        bool directory = false;
    };

    /**
     * Lists what is copied to the phone.
     *
     * @param install_dir Installation directory, with engine, game, user, defaults and the configuration files.
     * @param data_dir Folder of the V-Gears data files (the one that has engine/rtshaderlib), where the shader library is
     * taken from if the installation doesn't have it. May be empty.
     * @param user Copy the folder with the settings and the saves too. They replace the ones in the phone.
     */
    std::vector<Item> ListItems(const std::string& install_dir, const std::string& data_dir, bool user);

    /**
     * Arguments of adb for the program to copy an item.
     */
    std::vector<std::string> PushArguments(
      const std::string& serial, const Item& item, const std::string& package = PACKAGE
    );

    /**
     * Arguments of adb to make the folder an item goes to, and to remove what the item replaces.
     */
    std::vector<std::string> PrepareArguments(
      const std::string& serial, const Item& item, const std::string& package = PACKAGE
    );

    /**
     * Arguments of adb to make everything that was copied readable and writable by the app.
     *
     * adb copies as the user "shell", and on some phones (Android 16) the app can't use the folders of another user: it
     * can't even read the game files. Everything copied gets the permissions open to all.
     */
    std::vector<std::string> PermissionArguments(
      const std::string& serial, const std::vector<Item>& items, const std::string& package = PACKAGE
    );

    /**
     * Total size of the items, in bytes.
     */
    uint64_t TotalBytes(const std::vector<Item>& items);
}
