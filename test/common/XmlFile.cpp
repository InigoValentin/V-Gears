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
#include "TempFile.h"
#include "TestLog.h"
#include "common/XmlFile.h"

namespace{

    // Gives access to what the XML files read with.
    class TestXml : public XmlFile{

        public:

            explicit TestXml(const std::string& path): XmlFile(path){}

            TiXmlNode* Root(){return file_.RootElement();}

            bool Loaded() const{return normal_file_;}

            using XmlFile::GetBool;
            using XmlFile::GetInt;
            using XmlFile::GetFloat;
            using XmlFile::GetString;
            using XmlFile::GetVector2;
            using XmlFile::GetVector3;
            using XmlFile::GetQuaternion;
            using XmlFile::GetColourValue;
    };

}

BOOST_AUTO_TEST_CASE(TestXmlFileReadsAttributes){
    TestLog::Ensure();
    TempFile file(
      "<root a=\"5\" b=\"-2.5\" c=\"text\" d=\"true\" e=\"1 2\" f=\"1 2 3\" g=\"0.5 0.25 0 1\" h=\"1 0 0 0\"/>"
    );
    TestXml xml(file.Path());
    BOOST_REQUIRE(xml.Loaded());
    TiXmlNode* root = xml.Root();
    BOOST_CHECK_EQUAL(xml.GetInt(root, "a"), 5);
    BOOST_CHECK_CLOSE(xml.GetFloat(root, "b"), -2.5f, 0.001);
    BOOST_CHECK_EQUAL(xml.GetString(root, "c"), "text");
    BOOST_CHECK(xml.GetBool(root, "d"));
    BOOST_CHECK(xml.GetVector2(root, "e") == Ogre::Vector2(1, 2));
    BOOST_CHECK(xml.GetVector3(root, "f") == Ogre::Vector3(1, 2, 3));
    BOOST_CHECK(xml.GetColourValue(root, "g") == Ogre::ColourValue(0.5f, 0.25f, 0, 1));
    BOOST_CHECK(xml.GetQuaternion(root, "h") == Ogre::Quaternion(1, 0, 0, 0));
}

BOOST_AUTO_TEST_CASE(TestXmlFileGivesTheDefaultForMissingAttributes){
    TestLog::Ensure();
    TempFile file("<root/>");
    TestXml xml(file.Path());
    TiXmlNode* root = xml.Root();
    BOOST_CHECK_EQUAL(xml.GetInt(root, "x"), 0);
    BOOST_CHECK_EQUAL(xml.GetInt(root, "x", 7), 7);
    BOOST_CHECK_EQUAL(xml.GetFloat(root, "x", 1.5f), 1.5f);
    BOOST_CHECK_EQUAL(xml.GetString(root, "x", "none"), "none");
    BOOST_CHECK(xml.GetBool(root, "x", true));
    BOOST_CHECK(xml.GetVector3(root, "x", Ogre::Vector3(9, 9, 9)) == Ogre::Vector3(9, 9, 9));
}

BOOST_AUTO_TEST_CASE(TestXmlFileBadValuesGiveTheDefault){
    TestLog::Ensure();
    TempFile file("<root a=\"abc\" b=\"\" c=\"1 2\"/>");
    TestXml xml(file.Path());
    TiXmlNode* root = xml.Root();
    BOOST_CHECK_EQUAL(xml.GetInt(root, "a", 3), 3);
    BOOST_CHECK_EQUAL(xml.GetFloat(root, "b", 2.0f), 2.0f);
    // A vector with too few components is not read.
    BOOST_CHECK(xml.GetVector3(root, "c", Ogre::Vector3(1, 1, 1)) == Ogre::Vector3(1, 1, 1));
}

BOOST_AUTO_TEST_CASE(TestXmlFileAttributesOfTextNodesAreIgnored){
    TestLog::Ensure();
    TempFile file("<root>some text</root>");
    TestXml xml(file.Path());
    TiXmlNode* text = xml.Root()->FirstChild();
    BOOST_REQUIRE(text != nullptr);
    BOOST_CHECK_EQUAL(xml.GetInt(text, "a", 4), 4);
    BOOST_CHECK_EQUAL(xml.GetString(text, "a", "d"), "d");
}

BOOST_AUTO_TEST_CASE(TestXmlFileThatDoesNotExistOrIsBrokenIsNotLoaded){
    TestLog::Ensure();
    TestXml missing("/this/file/does/not/exist.xml");
    BOOST_CHECK(!missing.Loaded());
    TempFile broken("<root><unclosed></root>");
    TestXml xml(broken.Path());
    BOOST_CHECK(!xml.Loaded());
}
