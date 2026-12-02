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
#include <cstring>
#include <fstream>
#include <sstream>
#include "EngineHost.h"
#include "LgpBuilder.h"
#include "TestLog.h"
#include "installer/extractors/BattleModelTools.h"

namespace{

    typedef std::vector<u8> Bytes;

    struct Folder{
        boost::filesystem::path dir = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path();
        Folder(){boost::filesystem::create_directories(dir);}
        ~Folder(){boost::filesystem::remove_all(dir);}
        std::string Read(const std::string& file) const{
            std::ifstream in((dir / file).string().c_str());
            std::stringstream text;
            text << in.rdbuf();
            return text.str();
        }
    };

    void Put32(Bytes& b, uint32_t v){for (int i = 0; i < 4; ++ i) b.push_back((v >> (8 * i)) & 0xFF);}

    void PutFloat(Bytes& b, float v){
        uint32_t bits;
        std::memcpy(&bits, &v, 4);
        Put32(b, bits);
    }

    // A compiled HRC: 12 bytes of header, the number of bones, and then the bones (parent, length and offset of the polygon
    // file) at the end.
    Bytes Hrc(const std::vector<std::pair<uint32_t, float>>& bones, const std::vector<uint32_t>& offsets){
        Bytes b;
        Put32(b, 0);
        Put32(b, 0);
        Put32(b, 0);
        Put32(b, static_cast<uint32_t>(bones.size()));
        for (size_t i = 0; i < bones.size(); ++ i){
            Put32(b, bones[i].first);
            PutFloat(b, bones[i].second);
            Put32(b, offsets[i]);
        }
        return b;
    }

    bool Has(const std::string& text, const std::string& part){return text.find(part) != std::string::npos;}

}

BOOST_AUTO_TEST_CASE(TestBattleModelToolsReadsTheFilesOfAnLgp){
    TestLog::Ensure();
    Folder folder;
    const LgpBuilder::Bytes lgp = LgpBuilder::Lgp({{"aaaa", "first file"}, {"bbbb.hrc", "second"}});
    const std::string path = (folder.dir / "battle.lgp").string();
    std::ofstream(path.c_str(), std::ios::binary).write(reinterpret_cast<const char*>(lgp.data()), static_cast<std::streamsize>(lgp.size()));
    std::vector<LgpEntry> entries = ReadLgp(path);
    BOOST_REQUIRE_EQUAL(entries.size(), 2u);
    BOOST_CHECK_EQUAL(entries[0].name, "aaaa");
    BOOST_CHECK_EQUAL(entries[0].file.GetFileSize(), 10u);
    BOOST_CHECK_EQUAL(entries[1].name, "bbbb.hrc");
    BOOST_CHECK_EQUAL(entries[1].file.GetFileSize(), 6u);
}

BOOST_AUTO_TEST_CASE(TestBattleModelToolsDecompilesAHrcWithItsBonesAndMeshes){
    Folder folder;
    // The root has a polygon file, and the second bone (its child) has none.
    const Bytes compiled = Hrc({{0xFFFFFFFF, 2.5f}, {0, 1.0f}}, {12, 0});
    const std::string path = (folder.dir / "model.hrc").string();
    DecompileHrc(File(compiled.data(), 0, static_cast<u32>(compiled.size())), {"mesh_a.p"}, path, "skeleton_x");
    const std::string text = folder.Read("model.hrc");
    BOOST_CHECK(Has(text, ":HEADER_BLOCK 2\n:SKELETON skeleton_x\n"));
    BOOST_CHECK(Has(text, ":BONES 2\n\n"));
    // The root bone: its parent is "root", the length is written with the sign changed.
    BOOST_CHECK(Has(text, "bone0\nroot\n-2.5"));
    BOOST_CHECK(Has(text, "12 mesh_a.p\n\n"));
    // The second one hangs from the first, and has no polygons.
    BOOST_CHECK(Has(text, "bone1\nbone0\n-1."));
    BOOST_CHECK(Has(text, "\n0\n\n"));
}

BOOST_AUTO_TEST_CASE(TestBattleModelToolsBonesWithMoreMeshesThanNamesHaveNoName){
    Folder folder;
    const Bytes compiled = Hrc({{0xFFFFFFFF, 1.0f}, {0, 1.0f}}, {4, 8});
    const std::string path = (folder.dir / "model.hrc").string();
    DecompileHrc(File(compiled.data(), 0, static_cast<u32>(compiled.size())), {"one.p"}, path, "s");
    const std::string text = folder.Read("model.hrc");
    BOOST_CHECK(Has(text, "4 one.p\n\n"));
    BOOST_CHECK(Has(text, "8 \n\n"));
}

BOOST_AUTO_TEST_CASE(TestBattleModelToolsReloadsTheFolderOfTheModels){
    EngineHost::Get();
    Folder folder;
    Ogre::ResourceGroupManager* groups = Ogre::ResourceGroupManager::getSingletonPtr();
    // The installer has its group of resources of the models.
    if (!groups->resourceGroupExists("FFVII")) groups->createResourceGroup("FFVII");
    // The group does not have the folder yet: it is added.
    ReloadModelResources(groups, folder.dir.string());
    BOOST_CHECK(groups->resourceLocationExists(folder.dir.string(), "FFVII"));
    // And again, it is removed and added again.
    ReloadModelResources(groups, folder.dir.string());
    BOOST_CHECK(groups->resourceLocationExists(folder.dir.string(), "FFVII"));
    groups->removeResourceLocation(folder.dir.string(), "FFVII");
}
