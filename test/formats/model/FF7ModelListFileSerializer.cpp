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
#include "BinaryData.h"
#include "formats/model/FF7ModelListFile.h"
#include "formats/model/FF7ModelListFileSerializer.h"

namespace{

    using BinaryData::Bytes;
    using BinaryData::Put16;

    struct Animation{
        std::string name;
        uint16_t unknown;
    };

    struct Model{
        std::string name;
        uint16_t type;
        std::string hrc;
        std::string scale;
        std::vector<Animation> animations;
    };

    // A model list: 2 unused bytes, the number of models and the scale, then each model: name, type, HRC, scale,
    // number of animations, 30 bytes of lights, and the animations (name and an unknown value).
    Bytes ModelList(const std::vector<Model>& models, uint16_t count, uint16_t scale = 512){
        Bytes data;
        Put16(data, 0);
        Put16(data, count);
        Put16(data, scale);
        for (const Model& model : models){
            Put16(data, static_cast<uint16_t>(model.name.size()));
            data.insert(data.end(), model.name.begin(), model.name.end());
            Put16(data, model.type);
            BinaryData::PutText(data, model.hrc, 8);
            BinaryData::PutText(data, model.scale, 4);
            Put16(data, static_cast<uint16_t>(model.animations.size()));
            data.insert(data.end(), 30, 0);
            for (const Animation& animation : model.animations){
                Put16(data, static_cast<uint16_t>(animation.name.size()));
                data.insert(data.end(), animation.name.begin(), animation.name.end());
                Put16(data, animation.unknown);
            }
        }
        return data;
    }

    Bytes ModelList(const std::vector<Model>& models){return ModelList(models, static_cast<uint16_t>(models.size()));}

    void Import(const Bytes& data, VGears::ModelListFile& file){
        VGears::ModelListFileSerializer serializer;
        Ogre::DataStreamPtr stream = BinaryData::Stream(data);
        serializer.ImportModelListFile(stream, &file);
    }

}

BOOST_AUTO_TEST_CASE(TestModelListReadsModelsAndAnimations){
    VGears::ModelListFile file(nullptr, "models", 0, "test", true);
    Import(ModelList({
        {"cloud.lgp", 0, "AAAA", "0100", {{"idle.a", 1}, {"walk.a", 2}}},
        {"guard.lgp", 1, "BBBB", "0200", {}},
        {"other", 7, "CCCC", "0300", {{"x.a", 9}}},
    }), file);
    VGears::ModelListFile::ModelList& models = file.GetModels();
    BOOST_REQUIRE_EQUAL(models.size(), 3u);
    BOOST_CHECK_EQUAL(models[0].name, "cloud.lgp");
    BOOST_CHECK_EQUAL(models[0].type, VGears::ModelListFile::PLAYER);
    BOOST_CHECK_EQUAL(models[0].hrc_name, "AAAA");
    BOOST_CHECK_EQUAL(models[0].scale, "0100");
    BOOST_REQUIRE_EQUAL(models[0].animations.size(), 2u);
    BOOST_CHECK_EQUAL(models[0].animations[1].name, "walk.a");
    BOOST_CHECK_EQUAL(models[0].animations[1].unknown, 2);
    BOOST_CHECK_EQUAL(models[1].type, VGears::ModelListFile::NPC);
    BOOST_CHECK(models[1].animations.empty());
    // Any other type is unknown.
    BOOST_CHECK_EQUAL(models[2].type, VGears::ModelListFile::UNKNOWN);
}

BOOST_AUTO_TEST_CASE(TestModelListHRCNameOf8Characters){
    VGears::ModelListFile file(nullptr, "models", 0, "test", true);
    Import(ModelList({{"m", 0, "ABCDEFGH", "1234", {}}}), file);
    BOOST_CHECK_EQUAL(file.GetModels()[0].hrc_name, "ABCDEFGH");
    BOOST_CHECK_EQUAL(file.GetModels()[0].scale, "1234");
}

BOOST_AUTO_TEST_CASE(TestModelListWithoutModels){
    VGears::ModelListFile file(nullptr, "models", 0, "test", true);
    Import(ModelList({}), file);
    BOOST_CHECK(file.GetModels().empty());
}

BOOST_AUTO_TEST_CASE(TestModelListNamesLongerThan255Characters){
    // The length of a name is a 16 bit value: names of any length must be read, not just the ones that fit in a small
    // buffer.
    const std::string name(1000, 'n');
    VGears::ModelListFile file(nullptr, "models", 0, "test", true);
    Import(ModelList({{name, 0, "AAAA", "0100", {{std::string(300, 'a'), 5}}}}), file);
    BOOST_REQUIRE_EQUAL(file.GetModels().size(), 1u);
    BOOST_CHECK_EQUAL(file.GetModels()[0].name, name);
    BOOST_CHECK_EQUAL(file.GetModels()[0].animations[0].name.size(), 300u);
}

BOOST_AUTO_TEST_CASE(TestModelListNameLengthBiggerThanTheDataIsLimited){
    // A name of 65535 bytes in a file with a few bytes.
    Bytes data = ModelList({{"abc", 0, "AAAA", "0100", {}}});
    data[6] = 0xFF;
    data[7] = 0xFF;
    VGears::ModelListFile file(nullptr, "models", 0, "test", true);
    Import(data, file);
    BOOST_REQUIRE_EQUAL(file.GetModels().size(), 1u);
    BOOST_CHECK(file.GetModels()[0].name.size() < 100);
}

BOOST_AUTO_TEST_CASE(TestModelListCountsBiggerThanTheDataAreLimited){
    VGears::ModelListFile file(nullptr, "models", 0, "test", true);
    Import(ModelList({{"a", 0, "AAAA", "0100", {{"x", 1}}}}, 65535), file);
    BOOST_CHECK_EQUAL(file.GetModels().size(), 1u);
}

BOOST_AUTO_TEST_CASE(TestModelListTruncatedDataDoesNotCrash){
    const Bytes full = ModelList({
        {"cloud", 0, "AAAA", "0100", {{"idle.a", 1}, {"walk.a", 2}}}, {"guard", 1, "BBBB", "0200", {{"x.a", 3}}}
    });
    for (size_t length = 0; length <= full.size(); ++ length){
        VGears::ModelListFile file(nullptr, "models", 0, "test", true);
        Import(Bytes(full.begin(), full.begin() + length), file);
        BOOST_CHECK(file.GetModels().size() <= 2u);
    }
}
