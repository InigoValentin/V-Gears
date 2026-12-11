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

BOOST_AUTO_TEST_CASE(TestFieldTextWriterVariablesCanHaveAFormat){
    // The three kinds of variables share their numbers.
    const std::string xml = Convert(Section({Bytes{0xFE, 0xE1, 0xFE, 0xDF, 0xFE, 0xDE}}));
    BOOST_CHECK_MESSAGE(Has(xml,
      "<variable name=\"var0\" width=\"5\" /><variable name=\"var1\" format=\"hex\" /><variable name=\"var2\" />"
    ), xml);
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterStoredTextsTakeTheirPlaceAndLength){
    // The four bytes after the code are not characters of the text.
    Bytes text = {0xFE, 0xE2, 0x20, 0x03, 0x06, 0x00};
    const Bytes a = Encode("a");
    text.insert(text.end(), a.begin(), a.end());
    const std::string xml = Convert(Section({text}));
    BOOST_CHECK_MESSAGE(Has(xml, "<stored_text offset=\"800\" length=\"6\" />a</dialog>"), xml);
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterKeepsTheSpacesBetweenTwoCodes){
    const std::string xml = Convert(Section({Bytes{0xFE, 0xE9, 0x00, 0x00, 0xFE, 0xE9}}));
    BOOST_CHECK_MESSAGE(Has(xml, "<fixed_width /><![CDATA[  ]]><fixed_width />"), xml);
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterFlashAndRainbowStartAndEnd){
    const Bytes a = Encode("a");
    Bytes text = {0xFE, 0xDA};
    text.insert(text.end(), a.begin(), a.end());
    text.insert(text.end(), {0xFE, 0xDA, 0xFE, 0xDB});
    text.insert(text.end(), a.begin(), a.end());
    text.insert(text.end(), {0xFE, 0xDB});
    const std::string xml = Convert(Section({text}));
    BOOST_CHECK_MESSAGE(Has(xml, "<flash />a<flash /><rainbow />a<rainbow />"), xml);
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterWritesTheCharactersAfterZAsUtf8){
    // 0x5E marks "FIN" in mogu_1 and las2_3.
    const std::string xml = Convert(Section({Bytes{0x5E, 0x60, 0x87, 0xD1}}));
    BOOST_CHECK_MESSAGE(Has(xml, "~ÄßÒ</dialog>"), xml);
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

namespace{

    // The text of a dialog made of the bytes.
    std::string Dialog(const Bytes& bytes, bool english = true){
        const std::string xml = Convert(Section({bytes}), english);
        const size_t start = xml.find("<dialog");
        const size_t content = xml.find('>', start) + 1;
        return xml.substr(content, xml.find("</dialog>") - content);
    }

}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterNamesOfCharactersAndMembersOfTheParty){
    for (int i = 0; i < 9; ++ i)
        BOOST_CHECK_EQUAL(Dialog(Bytes{static_cast<u8>(0xEA + i)}), "<character id=\"" + std::to_string(i) + "\" />");
    for (int i = 0; i < 3; ++ i)
        BOOST_CHECK_EQUAL(Dialog(Bytes{static_cast<u8>(0xF3 + i)}), "<party pos=\"" + std::to_string(i) + "\" />");
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterButtonsAreImages){
    BOOST_CHECK_EQUAL(Dialog(Bytes{0xF6}), "<image sprite=\"ButtonCircle\" />");
    BOOST_CHECK_EQUAL(Dialog(Bytes{0xF7}), "<image sprite=\"ButtonTriangle\" />");
    BOOST_CHECK_EQUAL(Dialog(Bytes{0xF8}), "<image sprite=\"ButtonSquare\" />");
    BOOST_CHECK_EQUAL(Dialog(Bytes{0xF9}), "<image sprite=\"ButtonCross\" />");
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterEveryColour){
    const std::vector<std::pair<u8, std::string>> colours = {
      {0xD2, "0.6 0.6 0.6"}, {0xD3, "0.0 0.0 1.0"}, {0xD4, "1.0 0.0 0.0"}, {0xD5, "1.0 0.2 0.8"},
      {0xD6, "0.0 1.0 0.0"}, {0xD7, "0.0 1.0 0.8"}, {0xD8, "1.0 1.0 0.4"}
    };
    for (const auto& colour : colours){
        Bytes text = {0xFE, colour.first};
        const Bytes a = Encode("x");
        text.insert(text.end(), a.begin(), a.end());
        text.push_back(0xFE);
        text.push_back(0xD9);
        const std::string result = Dialog(text);
        BOOST_CHECK_MESSAGE(Has(result, "<colour value=\"" + colour.second + "\""), result);
        BOOST_CHECK_MESSAGE(Has(result, "x</colour>"), result);
    }
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterPauseForTheButtonAndEffects){
    BOOST_CHECK_EQUAL(Dialog(Bytes{0xFE, 0xDC}), "<pause_ok />");
    BOOST_CHECK_EQUAL(Dialog(Bytes{0xFE, 0xDA, 0xFE, 0xDB}), "<flash /><rainbow />");
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterEnglishSpacesAndSignsOfTheEndOfSentences){
    // 0xE0, 0xE1 and 0xE2 are runs of spaces of 10, 4 and 2 characters (the second one with a comma before).
    BOOST_CHECK_EQUAL(Dialog(Bytes{0xE0}), "<![CDATA[" + std::string(10, ' ') + "]]>");
    BOOST_CHECK_EQUAL(Dialog(Bytes{0xE1}), "<![CDATA[" + std::string(4, ' ') + "]]>");
    BOOST_CHECK_EQUAL(Dialog(Bytes{0xE2}).size(), 2u);
    BOOST_CHECK_EQUAL(Dialog(Bytes{0xE3}), ".");
    BOOST_CHECK_EQUAL(Dialog(Bytes{0xE4}), "!");
    BOOST_CHECK_EQUAL(Dialog(Bytes{0xA9}), "...");
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterUnknownCharacterIsMarkedWithItsCode){
    BOOST_CHECK_EQUAL(Dialog(Bytes{0xE5}), "[MISSING CHAR e5]");
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterJapaneseCodesAreWrittenOrMarked){
    // The second byte of a code of a page of characters selects the character: the ones with no character are marked.
    for (const u8 page : {0xFA, 0xFB, 0xFC, 0xFD}){
        for (const u8 index : {0x00, 0x01, 0x40, 0x7F, 0xFF}){
            const std::string result = Dialog(Bytes{page, index}, false);
            BOOST_CHECK(!result.empty());
        }
    }
    // A normal byte in Japanese.
    Dialog(Bytes{0x21, 0x22}, false);
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterAnErrorInOneFieldClosesTheDialogOfThePreviousOne){
    FieldTextWriter writer;
    const boost::filesystem::path file = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path();
    writer.Begin(file.string());
    // A text that ends in the middle of a code: it throws with the dialog open.
    Bytes broken = Section({Bytes{0xFE}});
    broken.pop_back();
    BOOST_CHECK_THROW(writer.Write(broken, "broken", true), std::out_of_range);
    // The next one finds the tag open and closes it.
    writer.Write(Section({Encode("ok")}), "next", true);
    writer.End();
    std::ifstream in(file.string().c_str());
    std::stringstream text;
    text << in.rdbuf();
    boost::filesystem::remove(file);
    BOOST_CHECK(Has(text.str(), "[ERROR exception]"));
    BOOST_CHECK(Has(text.str(), "<dialog name=\"next_0\">ok</dialog>"));
}

BOOST_AUTO_TEST_CASE(TestFieldTextWriterTheNumberOfTextsCanComeFromTheFirstOffset){
    // The count says one, but the first offset leaves room for three offsets: the table has three texts.
    Bytes d = {0x02, 0x05, 0x00, 0x00, 0x06, 0x00};
    d.insert(d.end(), {0x01, 0x00});
    const u8 first = 2 + 3 * 2;
    d.insert(d.end(), {first, 0x00, static_cast<u8>(first + 2), 0x00, static_cast<u8>(first + 4), 0x00});
    for (const char* text : {"a", "b", "c"}){
        d.push_back(static_cast<u8>(text[0] - 0x20));
        d.push_back(0xFF);
    }
    const std::string xml = Convert(d);
    BOOST_CHECK(Has(xml, "field_2\">c</dialog>"));
}
