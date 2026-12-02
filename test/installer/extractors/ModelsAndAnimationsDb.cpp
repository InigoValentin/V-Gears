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
#include "DataFolder.h"
#include "TestLog.h"
#include "installer/extractors/ModelsAndAnimationsDb.h"

BOOST_AUTO_TEST_CASE(TestModelsDbAnimationNamesAreLowerCaseWithTheExtension){
    ModelsAndAnimationsDb db;
    BOOST_CHECK_EQUAL(db.NormalizeAnimationName("IDLE"), "idle.a");
    BOOST_CHECK_EQUAL(db.NormalizeAnimationName("Walk.A"), "walk.a");
    BOOST_CHECK_EQUAL(db.NormalizeAnimationName("run.a"), "run.a");
    BOOST_CHECK_EQUAL(db.NormalizeAnimationName("A1B2.a"), "a1b2.a");
}

BOOST_AUTO_TEST_CASE(TestModelsDbSameAnimationWithDifferentCaseIsOne){
    ModelsAndAnimationsDb db;
    std::set<std::string>& animations = db.ModelAnimations("AAAA.HRC");
    animations.insert(db.NormalizeAnimationName("IDLE"));
    animations.insert(db.NormalizeAnimationName("idle.a"));
    BOOST_CHECK_EQUAL(animations.size(), 1u);
}

BOOST_AUTO_TEST_CASE(TestModelsDbModelsAreKeptByLowerCaseName){
    ModelsAndAnimationsDb db;
    db.ModelAnimations("ABCD.HRC").insert("a.a");
    // The same model with another case is the same entry.
    db.ModelAnimations("abcd.hrc").insert("b.a");
    BOOST_CHECK_EQUAL(db.map.size(), 1u);
    BOOST_CHECK_EQUAL(db.map.begin()->first, "abcd.hrc");
    BOOST_CHECK_EQUAL(db.ModelAnimations("ABCD.hrc").size(), 2u);
    // Another model has its own set, and asking for it creates it.
    BOOST_CHECK(db.ModelAnimations("other").empty());
    BOOST_CHECK_EQUAL(db.map.size(), 2u);
}

BOOST_AUTO_TEST_CASE(TestModelsDbMetadataNameIsAMesh){
    TestLog::Ensure();
    InDataFolder data;
    ModelsAndAnimationsDb db;
    const std::string name = db.ModelMetaDataName("AAAA.HRC");
    BOOST_CHECK(name.size() > 5);
    BOOST_CHECK_EQUAL(name.substr(name.size() - 5), ".mesh");
    // The name doesn't depend on the extension of the model.
    BOOST_CHECK_EQUAL(db.ModelMetaDataName("AAAA"), name);
}
