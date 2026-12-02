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
#include <vector>
#include "common/File.h"

namespace{

    const VGears::uint8 BYTES[] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06};

    // File is abstract-ish for the tests: the constructor that takes a buffer is public.
    File Make(){return File(BYTES, 0, sizeof(BYTES));}

}

BOOST_AUTO_TEST_CASE(TestFileReadsLittleEndianValues){
    const File file = Make();
    BOOST_CHECK_EQUAL(file.GetFileSize(), 6u);
    BOOST_CHECK_EQUAL(file.GetU8(0), 0x01);
    BOOST_CHECK_EQUAL(file.GetU16LE(0), 0x0201);
    BOOST_CHECK_EQUAL(file.GetU32LE(0), 0x04030201u);
    BOOST_CHECK_EQUAL(file.GetU32LE(2), 0x06050403u);
}

BOOST_AUTO_TEST_CASE(TestFileReadsPastTheEndAsZeros){
    // Many original files are read past their end by the parsers: it gives zeros, not memory that isn't the file's.
    const File file = Make();
    BOOST_CHECK_EQUAL(file.GetU8(6), 0);
    BOOST_CHECK_EQUAL(file.GetU8(0xFFFFFFFFu), 0);
    BOOST_CHECK_EQUAL(file.GetU16LE(5), 0x06);
    BOOST_CHECK_EQUAL(file.GetU32LE(4), 0x0605u);
    BOOST_CHECK_EQUAL(file.GetU32LE(0xFFFFFFFEu), 0u);
}

BOOST_AUTO_TEST_CASE(TestFileFromBufferWithOffset){
    const File file(BYTES, 2, 3);
    BOOST_CHECK_EQUAL(file.GetFileSize(), 3u);
    BOOST_CHECK_EQUAL(file.GetU8(0), 0x03);
    BOOST_CHECK_EQUAL(file.GetU8(2), 0x05);
    BOOST_CHECK_EQUAL(file.GetU8(3), 0);
    BOOST_CHECK_EQUAL(file.GetFileName(), "BUFFER");
}

BOOST_AUTO_TEST_CASE(TestFileFragmentOfAnotherFile){
    const File whole = Make();
    const File part(&whole, 1, 4);
    BOOST_CHECK_EQUAL(part.GetFileSize(), 4u);
    BOOST_CHECK_EQUAL(part.GetU8(0), 0x02);
    BOOST_CHECK_EQUAL(part.GetU8(3), 0x05);
    // The fragment keeps the name of the file.
    BOOST_CHECK_EQUAL(part.GetFileName(), whole.GetFileName());
}

BOOST_AUTO_TEST_CASE(TestFileFragmentThatEndsPastTheFileIsZeroPadded){
    const File whole = Make();
    const File part(&whole, 4, 6);
    BOOST_CHECK_EQUAL(part.GetFileSize(), 6u);
    BOOST_CHECK_EQUAL(part.GetU8(0), 0x05);
    BOOST_CHECK_EQUAL(part.GetU8(1), 0x06);
    BOOST_CHECK_EQUAL(part.GetU8(2), 0);
    BOOST_CHECK_EQUAL(part.GetU8(5), 0);
    const File outside(&whole, 100, 3);
    BOOST_CHECK_EQUAL(outside.GetFileSize(), 3u);
    BOOST_CHECK_EQUAL(outside.GetU8(0), 0);
}

BOOST_AUTO_TEST_CASE(TestFileCopy){
    const File whole = Make();
    const File copy(&whole);
    BOOST_CHECK_EQUAL(copy.GetFileSize(), 6u);
    BOOST_CHECK_EQUAL(copy.GetU32LE(0), 0x04030201u);
}

BOOST_AUTO_TEST_CASE(TestFileGetFileBuffer){
    const File file = Make();
    VGears::uint8 out[8];
    // Past the end is zeros, and what is inside is copied.
    file.GetFileBuffer(out, 4, 8);
    const VGears::uint8 expected[8] = {0x05, 0x06, 0, 0, 0, 0, 0, 0};
    BOOST_CHECK_EQUAL_COLLECTIONS(out, out + 8, expected, expected + 8);
    file.GetFileBuffer(out, 100, 4);
    for (int i = 0; i < 4; ++ i) BOOST_CHECK_EQUAL(out[i], 0);
}

BOOST_AUTO_TEST_CASE(TestFileSequentialReading){
    File file = Make();
    BOOST_CHECK_EQUAL(file.GetCurrentOffset(), 0u);
    BOOST_CHECK_EQUAL(file.readU8(), 0x01);
    BOOST_CHECK_EQUAL(file.readU16LE(), 0x0302);
    BOOST_CHECK_EQUAL(file.GetCurrentOffset(), 3u);
    BOOST_CHECK_EQUAL(file.readU32LE(), 0x00060504u);
    // Reading past the end moves the offset but gives zeros.
    BOOST_CHECK_EQUAL(file.readU8(), 0);
}

BOOST_AUTO_TEST_CASE(TestFileSetOffsetStaysInsideTheFile){
    File file = Make();
    file.SetOffset(2);
    BOOST_CHECK_EQUAL(file.GetCurrentOffset(), 2u);
    // An offset outside goes to the last byte.
    file.SetOffset(100);
    BOOST_CHECK_EQUAL(file.GetCurrentOffset(), 5u);
}
