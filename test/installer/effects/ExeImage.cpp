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
#include "installer/effects/ExeImage.h"

namespace{

    typedef std::vector<uint8_t> Bytes;

    struct Section{
        uint32_t address;       // Relative to the base of the image.
        uint32_t virtual_size;
        Bytes raw;
    };

    void Put(Bytes& b, size_t at, uint32_t value, int bytes){
        if (b.size() < at + bytes) b.resize(at + bytes, 0);
        for (int i = 0; i < bytes; ++ i) b[at + i] = (value >> (8 * i)) & 0xFF;
    }

    // A Windows executable of 32 bits with the given sections: DOS header, PE header with the image base, and the
    // headers of the sections, then the data of each one.
    Bytes Exe(uint32_t base, const std::vector<Section>& sections){
        Bytes b(0x40, 0);
        Put(b, 0, 0x5A4D, 2);
        Put(b, 0x3C, 0x40, 4);
        const size_t pe = 0x40;
        Put(b, pe, 0x00004550, 4);
        Put(b, pe + 6, static_cast<uint32_t>(sections.size()), 2);
        Put(b, pe + 20, 96, 2);                      // The size of the optional header.
        const size_t optional = pe + 24;
        Put(b, optional, 0x010B, 2);
        Put(b, optional + 28, base, 4);
        size_t header = optional + 96;
        size_t raw = header + 40 * sections.size();
        raw = (raw + 15) & ~size_t(15);
        Put(b, header + 40 * sections.size(), 0, 1);
        for (const Section& section : sections){
            Put(b, header + 8, section.virtual_size, 4);
            Put(b, header + 12, section.address, 4);
            Put(b, header + 16, static_cast<uint32_t>(section.raw.size()), 4);
            Put(b, header + 20, static_cast<uint32_t>(raw), 4);
            b.resize(std::max(b.size(), raw + section.raw.size()), 0);
            std::copy(section.raw.begin(), section.raw.end(), b.begin() + raw);
            raw += section.raw.size();
            header += 40;
        }
        return b;
    }

    struct File{
        boost::filesystem::path path = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path();
        explicit File(const Bytes& data){
            std::ofstream out(path.string().c_str(), std::ios::binary);
            out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
        }
        ~File(){boost::filesystem::remove(path);}
    };

}

BOOST_AUTO_TEST_CASE(TestExeImageReadsTheSections){
    File file(Exe(0x400000, {{0x1000, 8, {1, 2, 3, 4, 5, 6, 7, 8}}, {0x2000, 16, {9, 9}}}));
    ExeImage image(file.path.string());
    const auto& sections = image.GetSections();
    BOOST_REQUIRE_EQUAL(sections.size(), 2u);
    // The address is the base plus the one of the section.
    BOOST_CHECK_EQUAL(sections[0].address, 0x401000u);
    BOOST_CHECK_EQUAL(sections[0].data.size(), 8u);
    BOOST_CHECK_EQUAL(sections[0].data[7], 8);
    BOOST_CHECK_EQUAL(sections[1].address, 0x402000u);
    // The section is as big as its memory, with zeros after the data of the file.
    BOOST_CHECK_EQUAL(sections[1].data.size(), 16u);
    BOOST_CHECK_EQUAL(sections[1].data[1], 9);
    BOOST_CHECK_EQUAL(sections[1].data[2], 0);
}

BOOST_AUTO_TEST_CASE(TestExeImageSectionTakesTheBiggerSizeOfMemoryAndFile){
    File file(Exe(0x400000, {{0x1000, 2, {1, 2, 3, 4}}}));
    ExeImage image(file.path.string());
    BOOST_CHECK_EQUAL(image.GetSections()[0].data.size(), 4u);
}

BOOST_AUTO_TEST_CASE(TestExeImageEmptySectionsAreSkipped){
    File file(Exe(0x400000, {{0x1000, 0, {}}, {0x2000, 4, {1, 2, 3, 4}}}));
    ExeImage image(file.path.string());
    BOOST_REQUIRE_EQUAL(image.GetSections().size(), 1u);
    BOOST_CHECK_EQUAL(image.GetSections()[0].address, 0x402000u);
}

BOOST_AUTO_TEST_CASE(TestExeImageReadsDwordsByAddress){
    File file(Exe(0x400000, {{0x1000, 8, {0x78, 0x56, 0x34, 0x12, 0xEF, 0xBE, 0xAD, 0xDE}}}));
    ExeImage image(file.path.string());
    BOOST_CHECK_EQUAL(image.ReadDword(0x401000), 0x12345678u);
    BOOST_CHECK_EQUAL(image.ReadDword(0x401004), 0xDEADBEEFu);
    // Not aligned.
    BOOST_CHECK_EQUAL(image.ReadDword(0x401002), 0xBEEF1234u);
    // Outside of the sections, or not completely inside, is zero.
    BOOST_CHECK_EQUAL(image.ReadDword(0x400FFC), 0u);
    BOOST_CHECK_EQUAL(image.ReadDword(0x401005), 0u);
    BOOST_CHECK_EQUAL(image.ReadDword(0x500000), 0u);
}

BOOST_AUTO_TEST_CASE(TestExeImageFromSections){
    ExeImage image({{0x1000, {1, 0, 0, 0}}});
    BOOST_CHECK_EQUAL(image.ReadDword(0x1000), 1u);
}

BOOST_AUTO_TEST_CASE(TestExeImageRejectsWhatIsNotAnExecutable){
    BOOST_CHECK_THROW(ExeImage("/this/file/does/not/exist.exe"), std::runtime_error);
    File empty((Bytes()));
    BOOST_CHECK_THROW(ExeImage(empty.path.string()), std::runtime_error);
    File text(Bytes(200, 'a'));
    BOOST_CHECK_THROW(ExeImage(text.path.string()), std::runtime_error);
}

BOOST_AUTO_TEST_CASE(TestExeImageRejectsBrokenHeaders){
    Bytes not_pe = Exe(0x400000, {{0x1000, 4, {1, 2, 3, 4}}});
    not_pe[0x40] = 'X';
    File a(not_pe);
    BOOST_CHECK_THROW(ExeImage(a.path.string()), std::runtime_error);
    // A 64 bit executable has another magic number.
    Bytes sixty_four = Exe(0x400000, {{0x1000, 4, {1, 2, 3, 4}}});
    sixty_four[0x40 + 24] = 0x0B;
    sixty_four[0x40 + 25] = 0x02;
    File b(sixty_four);
    BOOST_CHECK_THROW(ExeImage(b.path.string()), std::runtime_error);
    // Without sections.
    File c(Exe(0x400000, {}));
    BOOST_CHECK_THROW(ExeImage(c.path.string()), std::runtime_error);
}

BOOST_AUTO_TEST_CASE(TestExeImageRejectsImpossibleSections){
    // A section that is too big for the address space.
    File big(Exe(0x400000, {{0x1000, 0x7FFFFFFF, {1}}}));
    BOOST_CHECK_THROW(ExeImage(big.path.string()), std::runtime_error);
    // A section at an address that is out of it.
    File far(Exe(0x7FFFFFFF, {{0x1000, 4, {1, 2, 3, 4}}}));
    BOOST_CHECK_THROW(ExeImage(far.path.string()), std::runtime_error);
}

BOOST_AUTO_TEST_CASE(TestExeImageRejectsTruncatedFiles){
    const Bytes full = Exe(0x400000, {{0x1000, 8, {1, 2, 3, 4, 5, 6, 7, 8}}});
    for (size_t length = 0; length < full.size(); length += 7){
        File file(Bytes(full.begin(), full.begin() + length));
        BOOST_CHECK_THROW(ExeImage(file.path.string()), std::runtime_error);
    }
}
