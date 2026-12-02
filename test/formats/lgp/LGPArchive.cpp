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
#include <OgreDataStream.h>
#include <OgreException.h>
#include <OgreLogManager.h>
#include <boost/filesystem.hpp>
#include <fstream>
#include <memory>
#include "TestLog.h"
#include <cstring>
#include <unistd.h>
#include <string>
#include <vector>
#include "formats/lgp/LGPArchive.h"

namespace{

    typedef std::vector<VGears::uint8> Bytes;

    struct Entry{
        std::string name;
        Bytes data;
        std::string folder;
    };

    void Append16(Bytes& out, uint16_t value){
        out.push_back(static_cast<VGears::uint8>(value & 0xFF));
        out.push_back(static_cast<VGears::uint8>(value >> 8));
    }

    void Append32(Bytes& out, uint32_t value){
        for (int i = 0; i < 4; ++ i) out.push_back(static_cast<VGears::uint8>((value >> (8 * i)) & 0xFF));
    }

    // Text in a field of a fixed size, padded with zeros.
    void AppendText(Bytes& out, const std::string& text, size_t size){
        for (size_t i = 0; i < size; ++ i) out.push_back(i < text.size() ? static_cast<VGears::uint8>(text[i]) : 0);
    }

    // Builds an LGP archive in memory: header, file table, lookup table, the folders of the files that have one, and
    // the data of each file (name, size and bytes).
    Bytes Lgp(const std::vector<Entry>& entries){
        const size_t table_size = 16 + 27 * entries.size();
        size_t folders = 0;
        for (size_t i = 0; i < entries.size(); ++ i) if (!entries[i].folder.empty()) ++ folders;
        const size_t conflicts_size = 2 + (folders > 0 ? 2 + folders * (128 + 2) : 0);
        size_t offset = table_size + 30 * 30 * 4 + conflicts_size;
        Bytes lgp;
        Append16(lgp, 0);
        AppendText(lgp, "SQUARESOFT", 10);
        Append32(lgp, static_cast<uint32_t>(entries.size()));
        for (size_t i = 0; i < entries.size(); ++ i){
            AppendText(lgp, entries[i].name, 20);
            Append32(lgp, static_cast<uint32_t>(offset));
            lgp.push_back(14);
            Append16(lgp, 0);
            offset += 24 + entries[i].data.size();
        }
        lgp.resize(lgp.size() + 30 * 30 * 4, 0);
        if (folders == 0) Append16(lgp, 0);
        else{
            Append16(lgp, 1);
            Append16(lgp, static_cast<uint16_t>(folders));
            for (size_t i = 0; i < entries.size(); ++ i){
                if (entries[i].folder.empty()) continue;
                AppendText(lgp, entries[i].folder, 128);
                Append16(lgp, static_cast<uint16_t>(i));
            }
        }
        for (size_t i = 0; i < entries.size(); ++ i){
            AppendText(lgp, entries[i].name, 20);
            Append32(lgp, static_cast<uint32_t>(entries[i].data.size()));
            lgp.insert(lgp.end(), entries[i].data.begin(), entries[i].data.end());
        }
        return lgp;
    }

    Bytes Data(const std::string& text){return Bytes(text.begin(), text.end());}

    // The archive, loaded from a temporary file like the game does (so that a truncated file behaves as it would in
    // the game, a memory stream doesn't allow to seek outside).
    class TestArchive : public VGears::LGPArchive{

        public:

            TestArchive(): VGears::LGPArchive(TempPath(), "LGP"){}

            ~TestArchive(){
                unload();
                boost::filesystem::remove(getName());
            }

            void LoadBytes(const Bytes& data){
                {
                    std::ofstream out(getName().c_str(), std::ios::binary | std::ios::trunc);
                    out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
                }
                load();
            }

        private:

            static std::string TempPath(){
                static int counter = 0;
                return (boost::filesystem::temp_directory_path()
                  / ("vgears-test-" + std::to_string(::getpid()) + "-" + std::to_string(counter ++) + ".lgp")).string();
            }
    };

    std::string Read(const Ogre::DataStreamPtr& stream){
        BOOST_REQUIRE(stream != nullptr);
        return stream->getAsString();
    }

}

BOOST_AUTO_TEST_CASE(TestLgpEmptyArchive){
    TestLog::Ensure();
    TestArchive archive;
    archive.LoadBytes(Lgp({}));
    BOOST_CHECK(archive.list()->empty());
    BOOST_CHECK(!archive.exists("anything"));
    BOOST_CHECK(archive.isReadOnly());
}

BOOST_AUTO_TEST_CASE(TestLgpListsAndOpensFiles){
    TestLog::Ensure();
    TestArchive archive;
    archive.LoadBytes(Lgp({{"one.tex", Data("first"), ""}, {"two.tex", Data("second file"), ""}, {"empty", Bytes(), ""}}));
    Ogre::StringVectorPtr names = archive.list();
    BOOST_REQUIRE_EQUAL(names->size(), 3u);
    BOOST_CHECK_EQUAL((*names)[0], "one.tex");
    BOOST_CHECK_EQUAL((*names)[1], "two.tex");
    BOOST_CHECK_EQUAL((*names)[2], "empty");
    BOOST_CHECK(archive.exists("one.tex"));
    BOOST_CHECK(!archive.exists("three.tex"));
    BOOST_CHECK_EQUAL(Read(archive.open("one.tex")), "first");
    BOOST_CHECK_EQUAL(Read(archive.open("two.tex")), "second file");
    BOOST_CHECK_EQUAL(archive.open("empty")->size(), 0u);
}

BOOST_AUTO_TEST_CASE(TestLgpFileNamesAreCaseSensitive){
    TestLog::Ensure();
    TestArchive archive;
    archive.LoadBytes(Lgp({{"File.Tex", Data("x"), ""}}));
    BOOST_CHECK(archive.isCaseSensitive());
    BOOST_CHECK(archive.exists("File.Tex"));
    BOOST_CHECK(!archive.exists("file.tex"));
}

BOOST_AUTO_TEST_CASE(TestLgpOpenOfAMissingFileGivesNothing){
    TestLog::Ensure();
    TestArchive archive;
    archive.LoadBytes(Lgp({{"one", Data("1"), ""}}));
    BOOST_CHECK(archive.open("missing") == nullptr);
}

BOOST_AUTO_TEST_CASE(TestLgpBinaryDataKeepsEveryByte){
    // Zeros and high bytes in the data must be kept, they are not text.
    Bytes data;
    for (int i = 0; i < 300; ++ i) data.push_back(static_cast<VGears::uint8>(i * 7));
    TestLog::Ensure();
    TestArchive archive;
    archive.LoadBytes(Lgp({{"bin", data, ""}}));
    Ogre::DataStreamPtr stream = archive.open("bin");
    BOOST_REQUIRE_EQUAL(stream->size(), data.size());
    Bytes read(data.size());
    stream->read(read.data(), read.size());
    BOOST_CHECK(read == data);
}

BOOST_AUTO_TEST_CASE(TestLgpFileInfoHasNameAndSize){
    TestLog::Ensure();
    TestArchive archive;
    archive.LoadBytes(Lgp({{"a.tex", Data("12345"), ""}}));
    Ogre::FileInfoListPtr infos = archive.listFileInfo();
    BOOST_REQUIRE_EQUAL(infos->size(), 1u);
    BOOST_CHECK_EQUAL((*infos)[0].filename, "a.tex");
    BOOST_CHECK_EQUAL((*infos)[0].basename, "a.tex");
    BOOST_CHECK_EQUAL((*infos)[0].uncompressedSize, 5u);
}

BOOST_AUTO_TEST_CASE(TestLgpFindWithAPattern){
    TestLog::Ensure();
    TestArchive archive;
    archive.LoadBytes(Lgp({
        {"aaaa.tex", Data("1"), ""}, {"bbbb.tex", Data("2"), ""}, {"cccc.hrc", Data("3"), ""}
    }));
    Ogre::StringVectorPtr tex = archive.find("*.tex");
    BOOST_REQUIRE_EQUAL(tex->size(), 2u);
    BOOST_CHECK_EQUAL((*tex)[0], "aaaa.tex");
    BOOST_CHECK_EQUAL((*tex)[1], "bbbb.tex");
    BOOST_CHECK_EQUAL(archive.find("cccc.*")->size(), 1u);
    BOOST_CHECK(archive.find("*.xyz")->empty());
    BOOST_CHECK_EQUAL(archive.find("*")->size(), 3u);
}

BOOST_AUTO_TEST_CASE(TestLgpFoldersOfTheFiles){
    TestLog::Ensure();
    TestArchive archive;
    archive.LoadBytes(Lgp({{"a", Data("1"), "dir_a"}, {"b", Data("2"), ""}, {"c", Data("3"), "dir_c"}}));
    BOOST_REQUIRE_EQUAL(archive.GetFiles().size(), 3u);
    BOOST_CHECK_EQUAL(archive.GetFiles()[0].folder, "dir_a");
    BOOST_CHECK_EQUAL(archive.GetFiles()[1].folder, "");
    BOOST_CHECK_EQUAL(archive.GetFiles()[2].folder, "dir_c");
    // The files are still found by their name.
    BOOST_CHECK_EQUAL(Read(archive.open("c")), "3");
}

BOOST_AUTO_TEST_CASE(TestLgpWritingIsNotSupported){
    TestLog::Ensure();
    TestArchive archive;
    archive.LoadBytes(Lgp({{"a", Data("1"), ""}}));
    BOOST_CHECK_THROW(archive.create("new"), Ogre::Exception);
    BOOST_CHECK_THROW(archive.remove("a"), Ogre::Exception);
}

BOOST_AUTO_TEST_CASE(TestLgpUnloadForgetsTheFiles){
    TestLog::Ensure();
    TestArchive archive;
    archive.LoadBytes(Lgp({{"a", Data("1"), ""}}));
    archive.unload();
    BOOST_CHECK(archive.list()->empty());
    BOOST_CHECK(!archive.exists("a"));
    BOOST_CHECK(archive.open("a") == nullptr);
    // It can be loaded again.
    archive.LoadBytes(Lgp({{"b", Data("2"), ""}}));
    BOOST_CHECK(archive.exists("b"));
    BOOST_CHECK(!archive.exists("a"));
}

BOOST_AUTO_TEST_CASE(TestLgpLoadAgainReplacesTheFiles){
    TestLog::Ensure();
    TestArchive archive;
    archive.LoadBytes(Lgp({{"a", Data("1"), ""}}));
    archive.LoadBytes(Lgp({{"b", Data("2"), ""}}));
    BOOST_CHECK(archive.exists("b"));
    BOOST_CHECK(!archive.exists("a"));
}

BOOST_AUTO_TEST_CASE(TestLgpTruncatedArchivesDoNotCrash){
    // Every prefix of a valid archive must be loaded without crashing or reading outside: a damaged download or a
    // partial file. The sanitizers check the reads when they are enabled.
    const Bytes full = Lgp({{"one.tex", Data("first file"), "folder"}, {"two.tex", Data("second"), ""}});
    for (size_t length = 0; length < full.size(); length += 7){
        TestLog::Ensure();
    TestArchive archive;
        archive.LoadBytes(Bytes(full.begin(), full.begin() + length));
        archive.list();
        archive.exists("one.tex");
        Ogre::DataStreamPtr stream = archive.open("two.tex");
        // What is missing is not made up: a file is never bigger than the whole archive.
        if (stream != nullptr) BOOST_CHECK_MESSAGE(stream->size() <= length, "prefix " << length << " size " << stream->size());
    }
}

BOOST_AUTO_TEST_CASE(TestLgpEmptyDataDoesNotCrash){
    TestLog::Ensure();
    TestArchive archive;
    archive.LoadBytes(Bytes());
    BOOST_CHECK(archive.open("anything") == nullptr);
}

BOOST_AUTO_TEST_CASE(TestLgpFileOffsetsOutsideTheArchiveDoNotCrash){
    Bytes lgp = Lgp({{"a", Data("data"), ""}});
    // The offset of the first file entry: after the header (12 bytes), the count (4) and the name (20).
    const size_t offset_position = 16 + 20;
    lgp[offset_position] = 0xFF;
    lgp[offset_position + 1] = 0xFF;
    lgp[offset_position + 2] = 0xFF;
    lgp[offset_position + 3] = 0x7F;
    TestLog::Ensure();
    TestArchive archive;
    archive.LoadBytes(lgp);
    BOOST_CHECK(archive.exists("a"));
    // The data is outside, so reading it gives what is available: nothing.
    Ogre::DataStreamPtr stream = archive.open("a");
    BOOST_CHECK(stream != nullptr);
}
