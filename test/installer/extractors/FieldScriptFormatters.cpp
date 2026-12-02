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
#include "installer/extractors/FieldScriptFormatters.h"

namespace{

    struct Fixture{

        Fixture(){
            TestLog::Ensure();
            models.reset(new VGears::ModelListFile(nullptr, "models", 0, "test", true));
            VGears::ModelListFile::ModelDescription with_animations;
            with_animations.name = "Cloud";
            // The model walks (aaff) and runs (aaga), after an animation without a name (zzzz).
            with_animations.animations = {{"zzzz.yos", 0}, {"aaff.yos", 0}, {"aaga.yos", 0}};
            VGears::ModelListFile::ModelDescription with_idle;
            with_idle.name = "Idle";
            with_idle.animations = {{"zzzz.yos", 0}, {"acfe.yos", 0}};
            VGears::ModelListFile::ModelDescription without_animations;
            without_animations.name = "Wall";
            models->GetModels() = {with_animations, without_animations, with_idle};
        }

        // The names of the fields, by ID.
        std::vector<std::string> fields = {"first", "second"};
        FieldSpawnPointsMap spawn_points;
        VGears::ModelListFilePtr models;
        InDataFolder data;
    };

}

BOOST_FIXTURE_TEST_SUITE(TestFieldScriptFormatters, Fixture)

BOOST_AUTO_TEST_CASE(TheNameOfASpawnPointHasTheFieldTheEntityTheFunctionAndTheAddress){
    BaseFF7FieldScriptFormatter formatter("field", fields, spawn_points);
    BOOST_CHECK_EQUAL(formatter.GetSpawnPointName(0, "Door", "script_1", 42), "field_Door_script_1_addr_42");
    BOOST_CHECK_EQUAL(formatter.GetMapName(1), "second");
}

BOOST_AUTO_TEST_CASE(FriendlyNamesFallBackToTheOnesOfTheScript){
    BaseFF7FieldScriptFormatter formatter("field", fields, spawn_points);
    // Nothing is known of this entity, this function or this variable.
    BOOST_CHECK_EQUAL(formatter.GetFriendlyEntityName("NoSuchEntity"), "NoSuchEntity");
    BOOST_CHECK_EQUAL(formatter.GetFriendlyFunctionName("NoSuchEntity", "script_9"), "script_9");
    BOOST_CHECK(formatter.GetFunctionComment("NoSuchEntity", "script_9").empty());
    BOOST_CHECK(formatter.GetFriendlyVarName(15, 255).empty());
    BOOST_CHECK_EQUAL(formatter.GetFriendlyCharName(0), "Cloud");
    BOOST_CHECK_EQUAL(formatter.GetFriendlyCharName(-5), "-5");
}

BOOST_AUTO_TEST_CASE(TheCollectorAddsTheMapJumpsToTheSpawnPointsOfTheFieldTheyLeadTo){
    FF7FieldScriptGatewayCollector collector("first", fields, spawn_points, 0);
    collector.AddSpawnPoint(1, "Door", "script_1", 33, 100, 200, 3, 64);
    collector.AddSpawnPoint(1, "Door", "script_2", 34, 101, 201, 4, 65);
    collector.AddSpawnPoint(0, "Exit", "script_1", 5, 1, 2, 3, 4);
    BOOST_REQUIRE_EQUAL(spawn_points.size(), 2u);
    const SpawnPointDb& to_second = spawn_points.at(1);
    BOOST_CHECK_EQUAL(to_second.target_field_id, 1u);
    BOOST_REQUIRE_EQUAL(to_second.gateways_to_this_field.size(), 2u);
    const SpawnPointDb::Record& record = to_second.gateways_to_this_field[0];
    BOOST_CHECK(record.from_script);
    BOOST_CHECK_EQUAL(record.field_id, 0u);
    BOOST_CHECK_EQUAL(record.entity_name, "Door");
    BOOST_CHECK_EQUAL(record.script_function_name, "script_1");
    BOOST_CHECK_EQUAL(record.gateway_index_or_map_jump_address, 33u);
    BOOST_CHECK_EQUAL(record.gateway.destination.x, 100);
    BOOST_CHECK_EQUAL(record.gateway.destination.z, 3);
    BOOST_CHECK_EQUAL(record.gateway.dir, 64);
}

BOOST_AUTO_TEST_CASE(AnimationsOfTheModelsAreNamedByTheirPosition){
    FF7FieldScriptFormatter formatter("field", models, fields, spawn_points);
    // The names that the metadata has for an animation, or the same one.
    BOOST_CHECK_EQUAL(formatter.GetFriendlyAnimationName(0, 1), "Walk");
    BOOST_CHECK_EQUAL(formatter.GetFriendlyAnimationName(0, 2), "Run");
    BOOST_CHECK_EQUAL(formatter.GetFriendlyAnimationName(0, 0), "zzzz");
    // A model or an animation that does not exist is named by the number of the animation.
    BOOST_CHECK_EQUAL(formatter.GetFriendlyAnimationName(5, 2), "2");
    BOOST_CHECK_EQUAL(formatter.GetFriendlyAnimationName(0, 9), "9");
    BOOST_CHECK_EQUAL(formatter.GetFriendlyAnimationName(1, 0), "0");
}

BOOST_AUTO_TEST_CASE(TheDefaultAnimationIsTheFirstOneUnlessTheModelHasAnIdle){
    FF7FieldScriptFormatter formatter("field", models, fields, spawn_points);
    // The first animation has no name of the metadata, so it is its own name.
    BOOST_CHECK_EQUAL(formatter.GetDefaultAnimationName(0), "zzzz");
    // A model that has an Idle plays it by itself.
    BOOST_CHECK_EQUAL(formatter.GetDefaultAnimationName(2), "");
    BOOST_CHECK_EQUAL(formatter.GetDefaultAnimationName(1), "");
    BOOST_CHECK_EQUAL(formatter.GetDefaultAnimationName(7), "");
}

BOOST_AUTO_TEST_CASE(MoveAnimationsAreTheWalkAndTheRunOfTheList){
    FF7FieldScriptFormatter formatter("field", models, fields, spawn_points);
    BOOST_CHECK_EQUAL(formatter.GetMoveAnimationName(0, 1), "Walk");
    BOOST_CHECK_EQUAL(formatter.GetMoveAnimationName(0, 2), "Run");
    BOOST_CHECK_EQUAL(formatter.GetMoveAnimationName(0, 3), "");
    BOOST_CHECK_EQUAL(formatter.GetMoveAnimationName(1, 1), "");
    BOOST_CHECK_EQUAL(formatter.GetMoveAnimationName(-1, 1), "");
    BOOST_CHECK_EQUAL(formatter.GetMoveAnimationName(9, 1), "");
}

BOOST_AUTO_TEST_SUITE_END()
