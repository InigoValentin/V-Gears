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
#include <cstring>
#include <string>
#include <vector>
#include "common/LzsFile.h"
#include "formats/LZSDataStream.h"

namespace{

    typedef std::vector<VGears::uint8> Bytes;

    // An LZS file: the length of the rest of the data, then the data.
    Bytes Lzs(const Bytes& payload){
        Bytes data;
        const uint32_t size = static_cast<uint32_t>(payload.size());
        for (int i = 0; i < 4; ++ i) data.push_back(static_cast<VGears::uint8>((size >> (8 * i)) & 0xFF));
        data.insert(data.end(), payload.begin(), payload.end());
        return data;
    }

    Ogre::DataStreamPtr Memory(const Bytes& data){
        Ogre::MemoryDataStream* stream = new Ogre::MemoryDataStream(data.size());
        if (!data.empty()) std::memcpy(stream->getPtr(), data.data(), data.size());
        return Ogre::DataStreamPtr(stream);
    }

    // Everything the stream gives, reading with the chunk size.
    std::string ReadAll(VGears::LZSDataStream& stream, size_t chunk){
        std::string result;
        std::vector<char> buffer(chunk);
        while (!stream.eof()){
            const size_t read = stream.read(buffer.data(), chunk);
            if (read == 0) break;
            result.append(buffer.data(), read);
        }
        return result;
    }

}

BOOST_AUTO_TEST_CASE(TestLzsStreamLiterals){
    VGears::LZSDataStream stream(Memory(Lzs({0x07, 'A', 'B', 'C'})));
    BOOST_CHECK_EQUAL(ReadAll(stream, 100), "ABC");
    BOOST_CHECK(stream.eof());
}

BOOST_AUTO_TEST_CASE(TestLzsStreamReferences){
    VGears::LZSDataStream stream(Memory(Lzs({0x07, 'A', 'B', 'C', 0xEE, 0xF0})));
    BOOST_CHECK_EQUAL(ReadAll(stream, 100), "ABCABC");
}

BOOST_AUTO_TEST_CASE(TestLzsStreamReferenceThatOverlapsItself){
    VGears::LZSDataStream stream(Memory(Lzs({0x01, 'A', 0xEE, 0xF2})));
    BOOST_CHECK_EQUAL(ReadAll(stream, 100), "AAAAAA");
}

BOOST_AUTO_TEST_CASE(TestLzsStreamReadsInSmallChunks){
    // The result doesn't depend on how much is read at a time.
    const Bytes data = Lzs({0xFF, 'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 0x01, 'i'});
    for (size_t chunk : {1, 2, 3, 5, 100}){
        VGears::LZSDataStream stream(Memory(data));
        BOOST_CHECK_EQUAL(ReadAll(stream, chunk), "abcdefghi");
    }
}

BOOST_AUTO_TEST_CASE(TestLzsStreamTellFollowsTheReads){
    VGears::LZSDataStream stream(Memory(Lzs({0x07, 'A', 'B', 'C'})));
    BOOST_CHECK_EQUAL(stream.tell(), 0u);
    char buffer[2];
    BOOST_CHECK_EQUAL(stream.read(buffer, 2), 2u);
    BOOST_CHECK_EQUAL(stream.tell(), 2u);
}

BOOST_AUTO_TEST_CASE(TestLzsStreamGivesTheSameAsTheBufferDecompression){
    // For the same data, the stream and LzsBuffer must give the same bytes. The data is generated with literals and
    // references that only point to what was already written.
    uint32_t state = 4242;
    auto next = [&state](){state = state * 1103515245u + 12345u; return static_cast<VGears::uint8>(state >> 16);};
    for (int round = 0; round < 50; ++ round){
        Bytes payload;
        size_t written = 0;
        while (payload.size() < 400){
            VGears::uint8 control = 0;
            Bytes group;
            for (int bit = 0; bit < 8; ++ bit){
                if (written < 3 || next() % 3 != 0){
                    control |= 1 << bit;
                    group.push_back(next());
                    ++ written;
                }
                else{
                    // A reference to a position that was written, at most 4095 back.
                    const size_t back = 1 + next() % std::min<size_t>(written, 255);
                    const size_t real = written - back;
                    const uint32_t offset = (real - 18) & 0xFFF;
                    const VGears::uint8 length = next() % 16;
                    group.push_back(static_cast<VGears::uint8>(offset & 0xFF));
                    group.push_back(static_cast<VGears::uint8>(((offset >> 4) & 0xF0) | length));
                    written += length + 3;
                }
            }
            payload.push_back(control);
            payload.insert(payload.end(), group.begin(), group.end());
        }
        const Bytes lzs = Lzs(payload);
        const Bytes expected = LzsBuffer::Decompress(lzs);
        VGears::LZSDataStream stream(Memory(lzs));
        const std::string result = ReadAll(stream, 64);
        BOOST_REQUIRE_EQUAL(result.size(), expected.size());
        BOOST_CHECK(std::memcmp(result.data(), expected.data(), expected.size()) == 0);
    }
}

BOOST_AUTO_TEST_CASE(TestLzsStreamWithoutAHeaderIsAnError){
    for (size_t size : {0, 1, 3}){
        const Bytes data(size, 0);
        BOOST_CHECK_THROW(
          [&data](){VGears::LZSDataStream stream(Memory(data));}(), Ogre::InvalidParametersException
        );
    }
}

BOOST_AUTO_TEST_CASE(TestLzsStreamTruncatedDataIsAnErrorNotAnOverread){
    // The header says there are 9 bytes, there are fewer: every length must end with the data it has, or an error.
    const Bytes full = Lzs({0x07, 'A', 'B', 'C', 0xEE, 0xF0, 0xFF, 'x', 'y'});
    for (size_t length = 4; length < full.size(); ++ length){
        VGears::LZSDataStream stream(Memory(Bytes(full.begin(), full.begin() + length)));
        try{
            std::string result = ReadAll(stream, 7);
            BOOST_CHECK(result.size() <= 64);
        }
        catch (const Ogre::Exception&){}
    }
}

BOOST_AUTO_TEST_CASE(TestLzsStreamCantSeek){
    VGears::LZSDataStream stream(Memory(Lzs({0x07, 'A', 'B', 'C'})));
    BOOST_CHECK_THROW(stream.skip(1), Ogre::UnimplementedException);
    BOOST_CHECK_THROW(stream.seek(1), Ogre::UnimplementedException);
}
