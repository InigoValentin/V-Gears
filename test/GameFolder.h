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

#pragma once

#include <boost/filesystem.hpp>
#include <fstream>
#include <string>
#include <vector>
#include "installer/extractors/MediaConverter.h"
#include "installer/formats/DiskImage.h"
#include "installer/steps/ExternalTools.h"

/**
 * A folder that has the files of the game that the installers read (data/..., ff7.exe) and one for their output, for the
 * tests of the installers. Both go away with the object.
 */
class GameFolder{

    public:

        GameFolder(): dir_(boost::filesystem::temp_directory_path() / boost::filesystem::unique_path("vgears-game-%%%%-%%%%")){
            boost::filesystem::create_directories(Game());
            boost::filesystem::create_directories(Output());
        }

        ~GameFolder(){
            boost::system::error_code ec;
            boost::filesystem::remove_all(dir_, ec);
        }

        GameFolder(const GameFolder&) = delete;

        GameFolder& operator=(const GameFolder&) = delete;

        /** Writes a file of the game, given its path in the disk (such as "data/battle/scene.bin"). */
        void Add(const std::string& relative, const std::string& content){
            const boost::filesystem::path file = Game() / relative;
            boost::filesystem::create_directories(file.parent_path());
            std::ofstream(file.string().c_str(), std::ios::binary).write(content.data(), static_cast<std::streamsize>(content.size()));
        }

        void Add(const std::string& relative, const std::vector<unsigned char>& content){
            Add(relative, std::string(content.begin(), content.end()));
        }

        /** The disk image made of the files. */
        DiskImage Disk() const{return DiskImage::FromExtractedFolder(Game().string());}

        boost::filesystem::path Game() const{return dir_ / "game";}

        /** The folder where the installers write, with a slash at the end as they expect. */
        std::string OutputDir() const{return Output().string() + "/";}

        boost::filesystem::path Output() const{return dir_ / "output";}

        std::string Read(const std::string& relative) const{
            std::ifstream in((Output() / relative).string().c_str(), std::ios::binary);
            return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        }

        bool Exists(const std::string& relative) const{return boost::filesystem::exists(Output() / relative);}

    private:

        boost::filesystem::path dir_;
};

#ifndef _WIN32
/**
 * Programs that behave like FFmpeg and TiMidity, that the converters of the installers use while this object lives. The
 * conversion copies the input to the output.
 */
class FakeTools{

    public:

        FakeTools(const bool working = true): previous_(ExternalTools::CurrentLocations()),
          dir_(boost::filesystem::temp_directory_path() / boost::filesystem::unique_path("vgears-tools-%%%%-%%%%")){
            boost::filesystem::create_directories(dir_);
            ExternalTools::Locations locations;
            if (working){
                locations.ffmpeg = Script("ffmpeg",
                  "#!/bin/sh\n"
                  "if [ \"$1\" = \"-version\" ]; then echo \"ffmpeg version 6.0 Copyright (c) the FFmpeg developers\"; exit 0; fi\n"
                  "if [ \"$2\" = \"-encoders\" ]; then echo \" A....D libvorbis  encoder\"; exit 0; fi\n"
                  "input=\"$6\"\nfor last; do :; done\n"
                  "if [ \"$input\" = \"-\" ]; then cat > \"$last\"; else cat \"$input\" > \"$last\"; fi\n");
                locations.timidity = Script("timidity",
                  "#!/bin/sh\n"
                  "if [ \"$1\" = \"-v\" ]; then echo \"TiMidity++ version 2.15.0\"; exit 0; fi\n"
                  "echo RENDERED; cat \"$2\"; exit 0\n");
            }
            else{
                // Nothing usable: the paths point to programs that fail.
                locations.ffmpeg = Script("ffmpeg", "#!/bin/sh\nexit 1\n");
                locations.timidity = Script("timidity", "#!/bin/sh\nexit 1\n");
            }
            // Only these programs, not the ones of the machine.
            locations.directories = {dir_.string()};
            ExternalTools::CurrentLocations() = locations;
        }

        ~FakeTools(){
            ExternalTools::CurrentLocations() = previous_;
            boost::system::error_code ec;
            boost::filesystem::remove_all(dir_, ec);
        }

        FakeTools(const FakeTools&) = delete;

        FakeTools& operator=(const FakeTools&) = delete;

    private:

        std::string Script(const std::string& name, const std::string& content){
            const boost::filesystem::path file = dir_ / name;
            std::ofstream(file.string().c_str()) << content;
            boost::filesystem::permissions(file, boost::filesystem::owner_all | boost::filesystem::group_read | boost::filesystem::others_read);
            return file.string();
        }

        ExternalTools::Locations previous_;
        boost::filesystem::path dir_;
};
#endif
