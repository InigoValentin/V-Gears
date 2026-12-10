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

#include "AndroidCopy.h"
#include <boost/filesystem.hpp>
#include <algorithm>
#include <cstdlib>
#include <sstream>

namespace fs = boost::filesystem;

namespace{

    uint64_t SizeOf(const fs::path& path){
        boost::system::error_code ec;
        if (fs::is_regular_file(path, ec)) return fs::file_size(path, ec);
        uint64_t total = 0;
        fs::recursive_directory_iterator it(path, ec), end;
        for (; !ec && it != end; it.increment(ec)){
            boost::system::error_code file_ec;
            if (fs::is_regular_file(it->path(), file_ec)){
                const uint64_t size = fs::file_size(it->path(), file_ec);
                if (!file_ec) total += size;
            }
        }
        return total;
    }

    AndroidCopy::Item MakeItem(const fs::path& source, const std::string& target, const bool replace){
        boost::system::error_code ec;
        AndroidCopy::Item item;
        item.source = source.string();
        item.target = target;
        item.replace = replace;
        item.directory = fs::is_directory(source, ec);
        item.bytes = SizeOf(source);
        return item;
    }
}

namespace AndroidCopy{

    std::string RemoteDirectory(const std::string& package){return "/sdcard/Android/data/" + package + "/files";}

    std::vector<std::string> ParseInstalledPackages(const std::string& output){
        std::vector<std::string> found;
        std::istringstream lines(output);
        std::string line;
        while (std::getline(lines, line)){
            while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
            for (const char* package : {PACKAGE, DEBUG_PACKAGE}){
                if (line == std::string("package:") + package) found.push_back(package);
            }
        }
        std::sort(found.begin(), found.end(), [](const std::string& a, const std::string& b){return a.size() < b.size();});
        return found;
    }

    std::string Device::Label() const{
        return (model.empty() ? std::string("Android device") : model) + " (" + serial + ")";
    }

    std::vector<Device> ParseDevices(const std::string& output){
        std::vector<Device> devices;
        std::istringstream lines(output);
        std::string line;
        while (std::getline(lines, line)){
            if (!line.empty() && line.back() == '\r') line.pop_back();
            // The header, and the messages when the server starts ("* daemon started successfully").
            if (line.empty() || line[0] == '*' || line.rfind("List of devices", 0) == 0) continue;
            std::istringstream fields(line);
            Device device;
            if (!(fields >> device.serial >> device.state)) continue;
            std::string field;
            while (fields >> field){
                if (field.rfind("model:", 0) == 0){
                    device.model = field.substr(6);
                    std::replace(device.model.begin(), device.model.end(), '_', ' ');
                }
            }
            devices.push_back(device);
        }
        return devices;
    }

    std::vector<std::string> AdbDirectories(const std::string& home, const std::string& android_home){
        std::vector<std::string> directories;
        if (!android_home.empty()) directories.push_back(android_home + "/platform-tools");
        if (!home.empty()){
            directories.push_back(home + "/Android/Sdk/platform-tools");
            directories.push_back(home + "/Library/Android/sdk/platform-tools");
            directories.push_back(home + "/AppData/Local/Android/Sdk/platform-tools");
        }
        return directories;
    }

    ExternalTools::Tool FindAdb(const ExternalTools::Environment& env){
        auto get = [](const char* name){const char* value = std::getenv(name); return std::string(value ? value : "");};
        std::string home = get("HOME");
        if (home.empty()) home = get("USERPROFILE");
        std::string sdk = get("ANDROID_HOME");
        if (sdk.empty()) sdk = get("ANDROID_SDK_ROOT");
        const std::vector<std::string> candidates = ExternalTools::Candidates(
          "adb", "", AdbDirectories(home, sdk), env
        );
        ExternalTools::Tool first_failure;
        for (const std::string& candidate : candidates){
            ExternalTools::Tool tool;
            tool.path = candidate;
            const ExternalTools::RunResult result = ExternalTools::Run(candidate, {"version"}, 15000);
            if (result.started && result.finished && result.output.find("Android Debug Bridge") != std::string::npos){
                tool.usable = true;
                tool.version = result.output.substr(0, result.output.find('\n'));
                return tool;
            }
            tool.problem = candidate + " is not adb";
            if (first_failure.path.empty()) first_failure = tool;
        }
        if (!first_failure.path.empty()) return first_failure;
        ExternalTools::Tool missing;
        missing.problem = "adb was not found";
        return missing;
    }

    std::vector<Item> ListItems(const std::string& install_dir, const std::string& data_dir, const bool user){
        std::vector<Item> items;
        boost::system::error_code ec;
        const fs::path root(install_dir);
        for (const char* name : {"engine", "defaults"}){
            if (fs::is_directory(root / name, ec)) items.push_back(MakeItem(root / name, name, true));
        }
        // The shader library of the engine is not part of old installations.
        if (!fs::is_directory(root / "engine" / "rtshaderlib", ec) && !data_dir.empty()){
            const fs::path library = fs::path(data_dir) / "engine" / "rtshaderlib";
            if (fs::is_directory(library, ec)) items.push_back(MakeItem(library, "engine/rtshaderlib", true));
        }
        // The game is copied in parts, so the progress moves.
        if (fs::is_directory(root / "game", ec)){
            std::vector<fs::path> parts;
            for (fs::directory_iterator it(root / "game", ec), end; !ec && it != end; it.increment(ec))
                parts.push_back(it->path());
            std::sort(parts.begin(), parts.end());
            for (const fs::path& part : parts){
                items.push_back(MakeItem(part, "game/" + part.filename().string(), fs::is_directory(part, ec)));
            }
        }
        if (user && fs::is_directory(root / "user", ec)) items.push_back(MakeItem(root / "user", "user", false));
        for (const char* name : {"plugins.cfg", "resources.cfg", "install.info"}){
            if (fs::is_regular_file(root / name, ec)) items.push_back(MakeItem(root / name, name, false));
        }
        return items;
    }

    std::vector<std::string> PushArguments(const std::string& serial, const Item& item, const std::string& package){
        // "/." copies the content of the folder into the target, whether it exists or not.
        const std::string source = item.directory ? item.source + "/." : item.source;
        return {"-s", serial, "push", source, RemoteDirectory(package) + "/" + item.target};
    }

    std::vector<std::string> PrepareArguments(const std::string& serial, const Item& item, const std::string& package){
        const std::string target = RemoteDirectory(package) + "/" + item.target;
        const std::string folder = item.directory ? target : target.substr(0, target.find_last_of('/'));
        std::string command = "mkdir -p '" + folder + "'";
        if (item.replace) command = "rm -rf '" + target + "' && " + command;
        return {"-s", serial, "shell", command};
    }

    std::vector<std::string> PermissionArguments(
      const std::string& serial, const std::vector<Item>& items, const std::string& package
    ){
        // The folders that hold the items (game/ for game/audio) were made by adb too, and are not items themselves.
        std::vector<std::string> parents;
        for (const Item& item : items){
            const size_t slash = item.target.find_last_of('/');
            if (slash == std::string::npos) continue;
            const std::string parent = item.target.substr(0, slash);
            if (std::find(parents.begin(), parents.end(), parent) == parents.end()) parents.push_back(parent);
        }
        std::string command;
        if (!parents.empty()){
            command = "chmod 777";
            for (const std::string& parent : parents) command += " '" + RemoteDirectory(package) + "/" + parent + "'";
            command += " && ";
        }
        command += "chmod -R 777";
        for (const Item& item : items) command += " '" + RemoteDirectory(package) + "/" + item.target + "'";
        return {"-s", serial, "shell", command};
    }

    uint64_t TotalBytes(const std::vector<Item>& items){
        uint64_t total = 0;
        for (const Item& item : items) total += item.bytes;
        return total;
    }
}
