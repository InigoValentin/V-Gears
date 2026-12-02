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
#include <boost/filesystem.hpp>
#include <fstream>
#include <sstream>
#include "installer/extractors/FieldTextWriter.h"

namespace{

    typedef std::vector<u8> Bytes;

    // Text in the encoding of the game: the letters are the ASCII ones minus 0x20.
    Bytes Encode(const std::string& text){
        Bytes out;
        for (char c : text) out.push_back(static_cast<u8>(c - 0x20));
        return out;
    }

    // The script section: 4 bytes of header, the offset to the dialogs (6), then the table (count and offsets from
    // the start of the table) and the texts, each ended with 0xFF.
    Bytes Section(const std::vector<Bytes>& texts){
        Bytes d = {0x02, 0x05, 0x00, 0x00, 0x06, 0x00};
        const size_t table = d.size();
        const size_t first = 2 + texts.size() * 2;
        d.push_back(static_cast<u8>(texts.size())); d.push_back(0);
        size_t offset = first;
        for (const Bytes& t : texts){
            d.push_back(static_cast<u8>(offset & 0xFF)); d.push_back(static_cast<u8>(offset >> 8));
            offset += t.size() + 1;
        }
        (void) table;
        for (const Bytes& t : texts){d.insert(d.end(), t.begin(), t.end()); d.push_back(0xFF);}
        return d;
    }

    // Writes the section and gives what the writer wrote.
    std::string Convert(const Bytes& section, bool english = true){
        const boost::filesystem::path file = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path();
        FieldTextWriter writer;
        writer.Begin(file.string());
        writer.Write(section, "field", english);
        writer.End();
        std::ifstream in(file.string().c_str());
        std::stringstream text;
        text << in.rdbuf();
        boost::filesystem::remove(file);
        return text.str();
    }

    bool Has(const std::string& text, const std::string& part){return text.find(part) != std::string::npos;}

}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterWritesEveryDialog){
    const std::string xml = Convert(Section({Encode("Hello"), Encode("World")}));
    BOOST_CHECK(Has(xml, "<texts>"));
    BOOST_CHECK(Has(xml, "<dialog name=\"field_0\">Hello</dialog>"));
    BOOST_CHECK(Has(xml, "<dialog name=\"field_1\">World</dialog>"));
    BOOST_CHECK(Has(xml, "</texts>"));
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterEscapesXml){
    const std::string xml = Convert(Section({Encode("a & b <c> \"d\" 'e'")}));
    BOOST_CHECK(Has(xml, "a &amp; b &lt;c&gt; &quot;d&quot; &apos;e&apos;"));
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterControlCodes){
    Bytes text = Encode("A");
    text.push_back(0xE8);                 // Next page.
    text.push_back(0xEA);                 // Character 0.
    text.push_back(0xF3);                 // Party member 0.
    const Bytes b = Encode("B");
    text.insert(text.end(), b.begin(), b.end());
    const std::string xml = Convert(Section({text}));
    BOOST_CHECK(Has(xml, ">A<next_page /><character id=\"0\" /><party pos=\"0\" />B</dialog>"));
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterColoursAreAlwaysClosed){
    // A colour that is never closed is closed at the end of the dialog.
    Bytes open = {0xFE, 0xD4};
    const Bytes a = Encode("red");
    open.insert(open.end(), a.begin(), a.end());
    std::string xml = Convert(Section({open}));
    BOOST_CHECK(Has(xml, "<colour value=\"1.0 0.0 0.0\">red</colour></dialog>"));
    // A colour that is closed without being opened doesn't write a closing tag.
    xml = Convert(Section({Bytes{0xFE, 0xD9}}));
    BOOST_CHECK(!Has(xml, "</colour>"));
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterVariablesAreNumberedInOrder){
    const std::string xml = Convert(Section({Bytes{0xFE, 0xDE, 0xFE, 0xDE}}));
    BOOST_CHECK(Has(xml, "<variable name=\"var0\" /><variable name=\"var1\" />"));
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterPauseHasItsTime){
    const std::string xml = Convert(Section({Bytes{0xFE, 0xDD, 0x2C, 0x01}}));
    BOOST_CHECK(Has(xml, "<pause time=\"300\" />"));
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterUnknownCharactersAreMarked){
    const std::string xml = Convert(Section({Bytes{0xFE, 0xA0}}));
    BOOST_CHECK_MESSAGE(Has(xml, "[MISSING 0xFE a0]"), xml);
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterTextWithoutEndMarkEndsWithTheSection){
    Bytes d = Section({Encode("abc")});
    d.pop_back();   // The end mark.
    BOOST_CHECK(Has(Convert(d), "abc</dialog>"));
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterWithoutRoomForTheTableWritesNoTexts){
    // The table of texts starts past the end of the section: no dialogs, and no crash.
    Bytes d = {0x02, 0x05, 0x00, 0x00, 0xF0, 0x00};
    const std::string xml = Convert(d);
    BOOST_CHECK(!Has(xml, "<dialog"));
    BOOST_CHECK(Has(xml, "</texts>"));
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterTruncatedSectionsDoNotCrash){
    const Bytes full = Section({Encode("Hello"), Bytes{0xFE, 0xDD, 0x01, 0x00}});
    for (size_t length = 0; length <= full.size(); ++ length){
        const Bytes cut(full.begin(), full.begin() + length);
        try{Convert(cut);}
        catch (const std::out_of_range&){}
    }
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterTooShortToHaveAnOffsetIsAnError){
    BOOST_CHECK_THROW(Convert(Bytes{1, 2, 3}), std::out_of_range);
}
