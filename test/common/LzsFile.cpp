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
#include <string>
#include <vector>
#include "TestLog.h"
#include "common/LzsFile.h"

namespace{

    typedef std::vector<VGears::uint8> Bytes;

    // Builds an LZS file: the length of the rest of the data, then the data.
    Bytes Lzs(const Bytes& payload){
        Bytes data;
        const uint32_t size = static_cast<uint32_t>(payload.size());
        for (int i = 0; i < 4; ++ i) data.push_back(static_cast<VGears::uint8>((size >> (8 * i)) & 0xFF));
        data.insert(data.end(), payload.begin(), payload.end());
        return data;
    }

    Bytes Text(const std::string& text){return Bytes(text.begin(), text.end());}

    std::string AsString(const Bytes& data){return std::string(data.begin(), data.end());}

}

BOOST_AUTO_TEST_CASE(TestLzsLiterals){
    // One control byte with three literal bits, then three bytes.
    const Bytes data = Lzs({0x07, 'A', 'B', 'C'});
    BOOST_CHECK_EQUAL(AsString(LzsBuffer::Decompress(data)), "ABC");
}

BOOST_AUTO_TEST_CASE(TestLzsReferenceToEarlierData){
    // "ABC", then a reference of 3 bytes to the start (offset 0xFEE is the start of the output when 3 bytes were
    // written: the offsets are relative to the 4096 byte ring buffer, which starts 18 bytes before).
    const Bytes data = Lzs({0x07, 'A', 'B', 'C', 0xEE, 0xF0});
    BOOST_CHECK_EQUAL(AsString(LzsBuffer::Decompress(data)), "ABCABC");
}

BOOST_AUTO_TEST_CASE(TestLzsReferenceThatOverlapsItself){
    // "A", then 5 bytes copied from the start: the copy reads what it is writing, so the byte repeats.
    const Bytes data = Lzs({0x01, 'A', 0xEE, 0xF2});
    BOOST_CHECK_EQUAL(AsString(LzsBuffer::Decompress(data)), "AAAAAA");
}

BOOST_AUTO_TEST_CASE(TestLzsReferenceBeforeTheStartIsZeros){
    // The ring buffer starts as zeros: a reference to what wasn't written gives them.
    const Bytes data = Lzs({0x00, 0x00, 0x00});
    const Bytes result = LzsBuffer::Decompress(data);
    BOOST_CHECK(result == Bytes(3, 0));
}

BOOST_AUTO_TEST_CASE(TestLzsReferenceLengthRange){
    // The length is the low nibble plus 3: 3 to 18.
    const Bytes longest = Lzs({0x01, 'A', 0xEE, 0xFF});
    BOOST_CHECK_EQUAL(AsString(LzsBuffer::Decompress(longest)), std::string(1 + 18, 'A'));
}

BOOST_AUTO_TEST_CASE(TestLzsControlByteIsReadAgainAfterEightItems){
    // Eight literals with the first control byte, and one more with a second one.
    const Bytes data = Lzs({0xFF, 'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 0x01, 'i'});
    BOOST_CHECK_EQUAL(AsString(LzsBuffer::Decompress(data)), "abcdefghi");
}

BOOST_AUTO_TEST_CASE(TestLzsEmptyBuffer){
    BOOST_CHECK(LzsBuffer::Decompress(Bytes()).empty());
}

BOOST_AUTO_TEST_CASE(TestLzsWithAnEmptyPayload){
    BOOST_CHECK(LzsBuffer::Decompress(Lzs(Bytes())).empty());
}

BOOST_AUTO_TEST_CASE(TestLzsWrongLengthIsNotLzs){
    TestLog::Ensure();
    // The first 4 bytes must be the size of the rest. If they aren't, it isn't LZS: a warning is logged and the data
    // is given back as it was, not decompressed.
    Bytes data = Lzs({0x07, 'A', 'B', 'C'});
    data[0] = 99;
    BOOST_CHECK(LzsBuffer::Decompress(data) == data);
    const Bytes other = Text("PNG data that is not lzs");
    BOOST_CHECK(LzsBuffer::Decompress(other) == other);
    // Shorter than the length field.
    BOOST_CHECK(LzsBuffer::Decompress(Bytes(2, 0)) == Bytes(2, 0));
}

BOOST_AUTO_TEST_CASE(TestLzsTruncatedReferenceDoesNotReadOutside){
    // A reference with its second byte missing: the missing byte reads as 0, and the result has a full reference.
    const Bytes data = Lzs({0x00, 0x05});
    BOOST_CHECK_EQUAL(LzsBuffer::Decompress(data).size(), 3u);
}

BOOST_AUTO_TEST_CASE(TestLzsAllReferencesOfRandomBytesStayInBounds){
    // Garbage with a valid length field: whatever it decodes to, it must stop and not read outside the buffer
    // (the sanitizers check that when they are enabled).
    uint32_t state = 12345;
    for (int round = 0; round < 200; ++ round){
        Bytes payload;
        const int size = 1 + round * 3;
        for (int i = 0; i < size; ++ i){
            state = state * 1103515245u + 12345u;
            payload.push_back(static_cast<VGears::uint8>(state >> 16));
        }
        const Bytes result = LzsBuffer::Decompress(Lzs(payload));
        // Each control bit gives 1 to 18 bytes, and there is at most one bit per input byte.
        BOOST_CHECK(result.size() <= payload.size() * 18);
    }
}

BOOST_AUTO_TEST_CASE(TestLzsFileFromBufferFragment){
    // A fragment of a bigger buffer: the file is read from the offset.
    Bytes data(5, 0xEE);
    const Bytes lzs = Lzs({0x07, 'X', 'Y', 'Z'});
    data.insert(data.end(), lzs.begin(), lzs.end());
    data.push_back(0xEE);
    LzsFile file(data.data(), 5, static_cast<u32>(lzs.size()));
    BOOST_CHECK_EQUAL(file.GetFileSize(), 3u);
    BOOST_CHECK_EQUAL(file.GetU8(0), 'X');
    BOOST_CHECK_EQUAL(file.GetU8(2), 'Z');
}
