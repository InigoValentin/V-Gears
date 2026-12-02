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
#include <cstdint>
#include <string>
#include <vector>
#include "TestLog.h"
#include "common/LzsFile.h"
#include "installer/formats/Lzs.h"

namespace{

    typedef std::vector<unsigned char> Bytes;

    // An LZS file: the length of the rest of the data, then the data.
    Bytes Packed(const Bytes& payload){
        Bytes data;
        const uint32_t size = static_cast<uint32_t>(payload.size());
        for (int i = 0; i < 4; ++ i) data.push_back(static_cast<unsigned char>((size >> (8 * i)) & 0xFF));
        data.insert(data.end(), payload.begin(), payload.end());
        return data;
    }

    std::string Text(const Bytes& data){return std::string(data.begin(), data.end());}

}

BOOST_AUTO_TEST_CASE(TestInstallerLzsLiteralsAndReferences){
    BOOST_CHECK_EQUAL(Text(Lzs::Decompress(Packed({0x07, 'A', 'B', 'C'}))), "ABC");
    BOOST_CHECK_EQUAL(Text(Lzs::Decompress(Packed({0x07, 'A', 'B', 'C', 0xEE, 0xF0}))), "ABCABC");
    // A copy that reads what it is writing repeats the byte.
    BOOST_CHECK_EQUAL(Text(Lzs::Decompress(Packed({0x01, 'A', 0xEE, 0xF2}))), "AAAAAA");
    // The control byte is read again after 8 items.
    BOOST_CHECK_EQUAL(
      Text(Lzs::Decompress(Packed({0xFF, 'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 0x01, 'i'}))), "abcdefghi"
    );
}

BOOST_AUTO_TEST_CASE(TestInstallerLzsReferenceToWhatWasNotWrittenIsZeros){
    const Bytes result = Lzs::Decompress(Packed({0x00, 0x00, 0x00}));
    BOOST_CHECK(result == Bytes(3, 0));
}

BOOST_AUTO_TEST_CASE(TestInstallerLzsWrongSizesGiveNothing){
    // Shorter than the header, or with a length that isn't the one of the data: nothing, and a message.
    BOOST_CHECK(Lzs::Decompress(Bytes()).empty());
    BOOST_CHECK(Lzs::Decompress(Bytes(3, 0)).empty());
    Bytes wrong = Packed({0x07, 'A', 'B', 'C'});
    wrong[0] = 99;
    BOOST_CHECK(Lzs::Decompress(wrong).empty());
    BOOST_CHECK(Lzs::Decompress(Packed(Bytes())).empty());
}

BOOST_AUTO_TEST_CASE(TestInstallerLzsLongOutputGrowsTheBuffer){
    // 200 groups of 8 references of 18 bytes make a lot more than the size of the input.
    Bytes payload = {0x01, 'x'};
    for (int i = 0; i < 400; ++ i){payload.push_back(0x00); payload.push_back(0xEE); payload.push_back(0xFF);}
    const Bytes result = Lzs::Decompress(Packed(payload));
    BOOST_CHECK(result.size() > 1000);
    BOOST_CHECK(result[0] == 'x');
}

BOOST_AUTO_TEST_CASE(TestInstallerLzsGivesTheSameAsTheEngineDecompressor){
    // The installer and the engine have each a decompressor for the same format.
    TestLog::Ensure();
    uint32_t state = 777;
    auto next = [&state](){state = state * 1103515245u + 12345u; return static_cast<unsigned char>(state >> 16);};
    for (int round = 0; round < 60; ++ round){
        Bytes payload;
        size_t written = 0;
        while (payload.size() < 300){
            unsigned char control = 0;
            Bytes group;
            for (int bit = 0; bit < 8; ++ bit){
                if (written < 3 || next() % 3 != 0){
                    control |= 1 << bit;
                    group.push_back(next());
                    ++ written;
                }
                else{
                    const size_t back = 1 + next() % std::min<size_t>(written, 255);
                    const uint32_t offset = static_cast<uint32_t>(written - back - 18) & 0xFFF;
                    const unsigned char length = next() % 16;
                    group.push_back(static_cast<unsigned char>(offset & 0xFF));
                    group.push_back(static_cast<unsigned char>(((offset >> 4) & 0xF0) | length));
                    written += length + 3;
                }
            }
            payload.push_back(control);
            payload.insert(payload.end(), group.begin(), group.end());
        }
        const Bytes data = Packed(payload);
        const Bytes installer = Lzs::Decompress(data);
        const std::vector<VGears::uint8> engine = LzsBuffer::Decompress(std::vector<VGears::uint8>(data.begin(), data.end()));
        BOOST_REQUIRE_EQUAL(installer.size(), engine.size());
        BOOST_CHECK(std::equal(installer.begin(), installer.end(), engine.begin()));
    }
}

BOOST_AUTO_TEST_CASE(TestInstallerLzsTruncatedReferenceDoesNotReadOutside){
    // A reference with its second byte missing (the sanitizers check the reads).
    BOOST_CHECK_NO_THROW(Lzs::Decompress(Packed({0x00, 0x05})));
    BOOST_CHECK_NO_THROW(Lzs::Decompress(Packed({0x00})));
}
