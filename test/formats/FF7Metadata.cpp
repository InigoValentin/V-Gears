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
#include "formats/FF7NameLookup.h"

namespace{

    const char* METADATA =
      "<metadata>"
      "<models><model name=\"AAAA\" target=\"cloud\"/><model name=\"BBBB.HRC\" target=\"barret\"/></models>"
      "<animations><animation name=\"walk\" target=\"cloud_walk\"/><animation name=\"run.a\" target=\"cloud_run\"/></animations>"
      "<scripts><CharacterIds><char Id=\"0\" Name=\"Cloud\"/></CharacterIds></scripts>"
      "</metadata>";

}

BOOST_AUTO_TEST_CASE(TestFF7MetadataModelsAreFoundByName){
    TestLog::Ensure();
    TempFile file(METADATA);
    VGears::FF7Metadata metadata(file.Path());
    BOOST_CHECK_EQUAL(metadata.Model("AAAA"), "cloud");
    BOOST_CHECK_EQUAL(metadata.Model("BBBB.HRC"), "barret");
}

BOOST_AUTO_TEST_CASE(TestFF7MetadataFallsBackToTheNameWithoutTheExtension){
    TestLog::Ensure();
    TempFile file(METADATA);
    VGears::FF7Metadata metadata(file.Path());
    // The model AAAA is found by AAAA.HRC too, and the animation walk by walk.a.
    BOOST_CHECK_EQUAL(metadata.Model("AAAA.HRC"), "cloud");
    BOOST_CHECK_EQUAL(metadata.Animation("walk.a"), "cloud_walk");
    BOOST_CHECK_EQUAL(metadata.Animation("run.a"), "cloud_run");
}

BOOST_AUTO_TEST_CASE(TestFF7MetadataUnknownNamesAreTheSameName){
    TestLog::Ensure();
    TempFile file(METADATA);
    VGears::FF7Metadata metadata(file.Path());
    BOOST_CHECK_EQUAL(metadata.Model("ZZZZ"), "ZZZZ");
    BOOST_CHECK_EQUAL(metadata.Model("ZZZZ.HRC"), "ZZZZ.HRC");
    BOOST_CHECK_EQUAL(metadata.Animation("jump.a"), "jump.a");
}

BOOST_AUTO_TEST_CASE(TestFF7MetadataWithoutSectionsIsEmpty){
    TestLog::Ensure();
    TempFile file("<metadata/>");
    VGears::FF7Metadata metadata(file.Path());
    BOOST_CHECK_EQUAL(metadata.Model("AAAA"), "AAAA");
}

BOOST_AUTO_TEST_CASE(TestFF7MetadataThatIsNotMetadataIsAnError){
    TestLog::Ensure();
    TempFile other("<something/>");
    BOOST_CHECK_THROW(VGears::FF7Metadata(other.Path()), std::runtime_error);
    BOOST_CHECK_THROW(VGears::FF7Metadata("/this/file/does/not/exist.xml"), std::runtime_error);
}
