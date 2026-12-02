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

#include <boost/filesystem.hpp>
#include <boost/test/unit_test.hpp>
#include <fstream>
#include "LgpBuilder.h"
#include "TestLog.h"
#include "installer/extractors/WorldArchive.h"

namespace{

    typedef LgpBuilder::Bytes Bytes;

    Bytes Lgp(const std::vector<std::pair<std::string, std::string>>& files){return LgpBuilder::Lgp(files);}

    struct Archive{
        boost::filesystem::path path = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path();
        explicit Archive(const Bytes& data){
            TestLog::Ensure();
            std::ofstream out(path.string().c_str(), std::ios::binary);
            out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
        }
        ~Archive(){boost::filesystem::remove(path);}
    };

}

BOOST_AUTO_TEST_CASE(TestWorldArchiveListsItsFiles){
    Archive file(Lgp({{"WM0.EV", "events"}, {"FIELD.TBL", "table"}, {"wm0.map", ""}}));
    WorldArchive archive(file.path.string());
    BOOST_REQUIRE_EQUAL(archive.Entries().size(), 3u);
    BOOST_CHECK_EQUAL(archive.Entries()[0].file_name, "WM0.EV");
    BOOST_CHECK_EQUAL(archive.Entries()[1].file_name, "FIELD.TBL");
}

BOOST_AUTO_TEST_CASE(TestWorldArchiveReadsTheDataOfAFile){
    Archive file(Lgp({{"A.BIN", "first file"}, {"B.BIN", "second"}}));
    WorldArchive archive(file.path.string());
    const Bytes first = archive.Read(archive.Entries()[0]);
    BOOST_CHECK_EQUAL(std::string(first.begin(), first.end()), "first file");
    const Bytes second = archive.Read(archive.Entries()[1]);
    BOOST_CHECK_EQUAL(std::string(second.begin(), second.end()), "second");
}

BOOST_AUTO_TEST_CASE(TestWorldArchiveOpensAFileAsAFragment){
    Archive file(Lgp({{"A.BIN", "abcdef"}}));
    WorldArchive archive(file.path.string());
    File opened = archive.Open(archive.Entries()[0]);
    BOOST_CHECK_EQUAL(opened.GetFileSize(), 6u);
    BOOST_CHECK_EQUAL(opened.GetU8(0), 'a');
    BOOST_CHECK_EQUAL(opened.GetU8(5), 'f');
}

BOOST_AUTO_TEST_CASE(TestWorldArchiveEmptyFilesGiveNoData){
    Archive file(Lgp({{"EMPTY", ""}}));
    WorldArchive archive(file.path.string());
    BOOST_CHECK(archive.Read(archive.Entries()[0]).empty());
}

BOOST_AUTO_TEST_CASE(TestWorldArchiveKnowsIfTheDataOfAFileIsInsideIt){
    Archive file(Lgp({{"A.BIN", "abc"}}));
    WorldArchive archive(file.path.string());
    BOOST_CHECK(archive.Contains(archive.Entries()[0]));
    VGears::LGPArchive::FileEntry outside = archive.Entries()[0];
    outside.data_size += 1000;
    BOOST_CHECK(!archive.Contains(outside));
    outside = archive.Entries()[0];
    outside.data_offset += 1000;
    BOOST_CHECK(!archive.Contains(outside));
}

BOOST_AUTO_TEST_CASE(TestWorldArchiveNamesInLowerCase){
    Archive file(Lgp({{"WM0.EV", "x"}, {"Field.Tbl", "x"}}));
    WorldArchive archive(file.path.string());
    BOOST_CHECK_EQUAL(WorldArchive::LowerName(archive.Entries()[0]), "wm0.ev");
    BOOST_CHECK_EQUAL(WorldArchive::LowerName(archive.Entries()[1]), "field.tbl");
}
