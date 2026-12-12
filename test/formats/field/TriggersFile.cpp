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

#include <array>
#include <boost/test/unit_test.hpp>
#include "BinaryData.h"
#include "formats/field/TriggersFile.h"

namespace{

    using BinaryData::Bytes;
    using BinaryData::Put16;
    using BinaryData::Put32;

    const size_t GATEWAYS = 12;
    const size_t TRIGGERS = 12;
    const size_t ARROWS = 12;
    // 9 + 1 + 2 + 8 + 4 + 8 + 24, 12 gateways of 24, 12 triggers of 16, 12 arrow flags, 12 arrows of 16.
    const size_t TRIGGERS_SIZE = 56 + 24 * GATEWAYS + 16 * TRIGGERS + 12 + 16 * ARROWS;

    void PutVertex(Bytes& data, int x, int y, int z){
        Put16(data, static_cast<uint16_t>(x));
        Put16(data, static_cast<uint16_t>(y));
        Put16(data, static_cast<uint16_t>(z));
    }

    // A triggers section. Each gateway, trigger and arrow gets values based on its index, so a mix-up shows.
    Bytes Triggers(uint8_t control){
        Bytes data;
        BinaryData::PutText(data, "field_01", 9);
        data.push_back(control);
        Put16(data, static_cast<uint16_t>(-300));
        Put16(data, static_cast<uint16_t>(-100)); // Camera range: left, top, right, bottom.
        Put16(data, 200);
        Put16(data, 300);
        Put16(data, 400);
        for (int flag = 1; flag <= 4; ++ flag) data.push_back(static_cast<uint8_t>(flag));
        Put16(data, 320);
        Put16(data, 240);
        Put16(data, 640);
        Put16(data, 480);
        // Scroll and parallax of the layers 2 and 3, then 8 unknown bytes.
        for (int scroll : {-384, 2, 3, 4}) Put16(data, static_cast<uint16_t>(scroll));
        for (int parallax : {256, 128, 0, 32}) Put16(data, static_cast<uint16_t>(parallax));
        data.insert(data.end(), 8, 0x55);
        for (size_t i = 0; i < GATEWAYS; ++ i){
            PutVertex(data, static_cast<int>(i), -static_cast<int>(i), 1);
            PutVertex(data, static_cast<int>(i) + 10, 2, 3);
            PutVertex(data, 100 + static_cast<int>(i), 200, -300);
            Put16(data, static_cast<uint16_t>(1000 + i));
            for (int dir = 0; dir < 4; ++ dir) data.push_back(static_cast<uint8_t>(i + dir));
        }
        for (size_t i = 0; i < TRIGGERS; ++ i){
            PutVertex(data, static_cast<int>(i), 5, 6);
            PutVertex(data, 7, 8, static_cast<int>(i));
            data.push_back(static_cast<uint8_t>(i));
            data.push_back(static_cast<uint8_t>(i + 1));
            data.push_back(static_cast<uint8_t>(i + 2));
            data.push_back(static_cast<uint8_t>(i + 3));
        }
        for (size_t i = 0; i < 12; ++ i) data.push_back(static_cast<uint8_t>(i % 2));
        for (size_t i = 0; i < ARROWS; ++ i){
            Put32(data, static_cast<uint32_t>(i));
            Put32(data, static_cast<uint32_t>(i * 2));
            Put32(data, static_cast<uint32_t>(i * 3));
            Put32(data, static_cast<uint32_t>(i * 4));
        }
        return data;
    }

    void Import(const Bytes& data, VGears::TriggersFile& file){
        VGears::TriggerFileSerializer serializer;
        Ogre::DataStreamPtr stream = BinaryData::Stream(data);
        serializer.ImportTriggerFile(stream, &file);
    }

}

BOOST_AUTO_TEST_CASE(TestTriggersSectionSize){
    BOOST_CHECK_EQUAL(Triggers(128).size(), TRIGGERS_SIZE);
}

BOOST_AUTO_TEST_CASE(TestTriggersCameraRange){
    VGears::TriggersFile file(nullptr, "triggers", 0, "test", true);
    Import(Triggers(128), file);
    BOOST_CHECK_EQUAL(file.GetCameraRange().left, -100);
    BOOST_CHECK_EQUAL(file.GetCameraRange().top, 200);
    BOOST_CHECK_EQUAL(file.GetCameraRange().right, 300);
    BOOST_CHECK_EQUAL(file.GetCameraRange().bottom, 400);
}

BOOST_AUTO_TEST_CASE(TestTriggersBackgroundLayers){
    VGears::TriggersFile file(nullptr, "triggers", 0, "test", true);
    Import(Triggers(128), file);
    const std::array<int16_t, 4> sizes = {320, 240, 640, 480};
    const std::array<int16_t, 4> scrolls = {-384, 2, 3, 4};
    const std::array<int16_t, 4> parallax = {256, 128, 0, 32};
    for (size_t i = 0; i < 4; ++ i){
        BOOST_CHECK_EQUAL(file.GetBackgroundLayerSizes()[i], sizes[i]);
        BOOST_CHECK_EQUAL(file.GetBackgroundLayerScroll()[i], scrolls[i]);
        BOOST_CHECK_EQUAL(file.GetBackgroundLayerParallax()[i], parallax[i]);
    }
}

BOOST_AUTO_TEST_CASE(TestTriggersGateways){
    VGears::TriggersFile file(nullptr, "triggers", 0, "test", true);
    Import(Triggers(128), file);
    const auto& gateways = file.GetGateways();
    for (size_t i = 0; i < GATEWAYS; ++ i){
        const int n = static_cast<int>(i);
        BOOST_CHECK_EQUAL(gateways[i].exit_line[0].x, n);
        BOOST_CHECK_EQUAL(gateways[i].exit_line[0].y, -n);
        BOOST_CHECK_EQUAL(gateways[i].exit_line[0].z, 1);
        BOOST_CHECK_EQUAL(gateways[i].exit_line[1].x, n + 10);
        BOOST_CHECK_EQUAL(gateways[i].destination.x, 100 + n);
        BOOST_CHECK_EQUAL(gateways[i].destination.y, 200);
        BOOST_CHECK_EQUAL(gateways[i].destination.z, -300);
        BOOST_CHECK_EQUAL(gateways[i].destination_field_id, 1000 + n);
        BOOST_CHECK_EQUAL(gateways[i].dir, n);
        BOOST_CHECK_EQUAL(gateways[i].dir_copy3, n + 3);
    }
}

BOOST_AUTO_TEST_CASE(TestTriggersBackgroundTriggers){
    VGears::TriggersFile file(nullptr, "triggers", 0, "test", true);
    Import(Triggers(128), file);
    const auto& triggers = file.GetBackgroundTriggers();
    for (size_t i = 0; i < TRIGGERS; ++ i){
        const int n = static_cast<int>(i);
        BOOST_CHECK_EQUAL(triggers[i].trigger_line[0].x, n);
        BOOST_CHECK_EQUAL(triggers[i].trigger_line[1].z, n);
        BOOST_CHECK_EQUAL(triggers[i].background_parameter, n);
        BOOST_CHECK_EQUAL(triggers[i].background_state, n + 1);
        BOOST_CHECK_EQUAL(triggers[i].behavior, n + 2);
        BOOST_CHECK_EQUAL(triggers[i].sound_id, n + 3);
    }
}

BOOST_AUTO_TEST_CASE(TestTriggersMovementRotation){
    // The control byte is the rotation of the movement: 128 is none, and 128 steps are half a turn.
    VGears::TriggersFile straight(nullptr, "triggers", 0, "test", true);
    Import(Triggers(128), straight);
    BOOST_CHECK_SMALL(straight.MovementRotation(), 0.0001f);
    VGears::TriggersFile quarter(nullptr, "triggers", 0, "test", true);
    Import(Triggers(192), quarter);
    BOOST_CHECK_CLOSE(quarter.MovementRotation(), 90.0f, 0.001);
    VGears::TriggersFile back(nullptr, "triggers", 0, "test", true);
    Import(Triggers(0), back);
    BOOST_CHECK_CLOSE(back.MovementRotation(), -180.0f, 0.001);
}

BOOST_AUTO_TEST_CASE(TestTriggersTruncatedSectionsGiveZeros){
    // A section that is cut reads the rest as zeros, whatever the length is.
    const Bytes full = Triggers(128);
    for (size_t length = 0; length <= full.size(); length += 13){
        VGears::TriggersFile file(nullptr, "triggers", 0, "test", true);
        Import(Bytes(full.begin(), full.begin() + length), file);
        const auto& gateways = file.GetGateways();
        // The last gateway only has data if the section reaches it.
        if (length < 56 + 24 * (GATEWAYS - 1)) BOOST_CHECK_EQUAL(gateways[GATEWAYS - 1].destination_field_id, 0);
    }
}

BOOST_AUTO_TEST_CASE(TestTriggersImportAgainReplacesTheData){
    VGears::TriggersFile file(nullptr, "triggers", 0, "test", true);
    Import(Triggers(128), file);
    Import(Bytes(), file);
    BOOST_CHECK_EQUAL(file.GetGateways()[3].destination_field_id, 0);
    BOOST_CHECK_EQUAL(file.GetCameraRange().right, 0);
}
