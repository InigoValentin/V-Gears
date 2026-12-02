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
#include <zlib.h>
#include "installer/extractors/KernelDataInstaller.h"

/**
 * Builds the files that the kernel installer reads, with the data that a test gives, so that the tests don't need the
 * ones of the original game: KERNEL.BIN (sections of gzip data, each with a header of 6 bytes) and ff7.exe (a file of
 * zeros where the tables are filled).
 */
namespace KernelBuilder{

    typedef std::vector<unsigned char> Bytes;

    /** The text in the encoding of the game, where the letters are the ASCII ones minus 0x20. */
    inline Bytes Encode(const std::string& text){
        Bytes out;
        for (const char c : text) out.push_back(static_cast<unsigned char>(c - 0x20));
        return out;
    }

    /** A list of texts, as the sections of names and descriptions have them: a table of offsets and the texts ended with 0xFF. */
    inline Bytes TextSection(const std::vector<std::string>& texts){
        Bytes out(texts.size() * 2, 0);
        for (size_t i = 0; i < texts.size(); ++ i){
            const size_t offset = out.size();
            out[i * 2] = static_cast<unsigned char>(offset & 0xFF);
            out[i * 2 + 1] = static_cast<unsigned char>(offset >> 8);
            const Bytes text = Encode(texts[i]);
            out.insert(out.end(), text.begin(), text.end());
            out.push_back(0xFF);
        }
        return out;
    }

    inline void Put16(Bytes& out, const unsigned value){
        out.push_back(static_cast<unsigned char>(value & 0xFF));
        out.push_back(static_cast<unsigned char>((value >> 8) & 0xFF));
    }

    inline void Put32(Bytes& out, const unsigned value){
        Put16(out, value & 0xFFFF);
        Put16(out, value >> 16);
    }

    /** The data compressed as a gzip file. */
    inline Bytes GZip(const Bytes& data){
        z_stream stream = {};
        deflateInit2(&stream, Z_BEST_COMPRESSION, Z_DEFLATED, 31, 8, Z_DEFAULT_STRATEGY);
        Bytes out(deflateBound(&stream, static_cast<uLong>(data.size())) + 32);
        stream.next_in = const_cast<unsigned char*>(data.data());
        stream.avail_in = static_cast<uInt>(data.size());
        stream.next_out = out.data();
        stream.avail_out = static_cast<uInt>(out.size());
        deflate(&stream, Z_FINISH);
        out.resize(stream.total_out);
        deflateEnd(&stream);
        return out;
    }

    /** The file KERNEL.BIN with the sections in the given positions (the other ones are empty). */
    inline Bytes Kernel(const std::vector<std::pair<int, Bytes>>& sections){
        int count = 0;
        for (const auto& section : sections) count = std::max(count, section.first + 1);
        Bytes out;
        for (int index = 0; index < count; ++ index){
            Bytes data = {0};
            for (const auto& section : sections) if (section.first == index) data = section.second;
            const Bytes compressed = GZip(data);
            Put16(out, static_cast<unsigned>(compressed.size()));
            Put16(out, static_cast<unsigned>(data.size()));
            Put16(out, static_cast<unsigned>(index));
            out.insert(out.end(), compressed.begin(), compressed.end());
        }
        return out;
    }

    /** A temporary folder with KERNEL.BIN and ff7.exe, that goes away with the object. */
    class Files{

        public:

            Files(): dir_(boost::filesystem::temp_directory_path() / boost::filesystem::unique_path("vgears-kernel-%%%%-%%%%")){
                boost::filesystem::create_directories(dir_);
            }

            ~Files(){
                boost::system::error_code ec;
                boost::filesystem::remove_all(dir_, ec);
            }

            Files(const Files&) = delete;

            Files& operator=(const Files&) = delete;

            /** Writes KERNEL.BIN. */
            void Kernel(const std::vector<std::pair<int, Bytes>>& sections){
                const Bytes data = KernelBuilder::Kernel(sections);
                std::ofstream((dir_ / "KERNEL.BIN").string().c_str(), std::ios::binary).write(
                  reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
            }

            /** Writes ff7.exe with the bytes at the offsets (the executable is zeros up to the end of the last bytes). */
            void Exe(const std::vector<std::pair<size_t, Bytes>>& pieces){
                size_t size = 0;
                for (const auto& piece : pieces) size = std::max(size, piece.first + piece.second.size());
                Bytes data(size + 0x100, 0);
                for (const auto& piece : pieces) std::copy(piece.second.begin(), piece.second.end(), data.begin() + piece.first);
                std::ofstream((dir_ / "ff7.exe").string().c_str(), std::ios::binary).write(
                  reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
            }

            std::string KernelPath() const{return (dir_ / "KERNEL.BIN").string();}

            std::string ExePath() const{return (dir_ / "ff7.exe").string();}

            std::string Output(const std::string& name) const{return (dir_ / name).string();}

            std::string Read(const std::string& name) const{
                std::ifstream in((dir_ / name).string().c_str());
                return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            }

        private:

            boost::filesystem::path dir_;
    };

}
