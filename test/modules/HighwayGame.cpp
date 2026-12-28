/*
 * Copyright (C) 2026 The V-Gears Team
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
#include "modules/minigame/HighwayGame.h"

using VGears::HighwayGame;

namespace{

    /** Made up numbers: those of ff7.exe are only in the installed data. */
    HighwayGame::Rules TestRules(){
        const std::pair<const char*, int> values[] = {
            {"road_speed", 100},
            {"road_edge", 30}, {"barrier_height", -80}, {"rider_ahead", 5000}, {"segment_length", 200},
            {"road_drawn", 40}, {"road_end_tile", 4},
            {"health_full", 10000},
            {"first_spawn_frame", 100},
            {"spawn_chance", 50},
            {"spawn_x_left", -38400},
            {"spawn_x_middle", 0},
            {"spawn_x_right", 38400},
            {"spawn_z", -512000},
            {"enemy_health_0", 8},
            {"enemy_health_1", 50},
            {"enemy_health_2", 25},
            {"player_start_z", 307200},
            {"player_min_z", 153600},
            {"player_max_z", 768000},
            {"truck_start_z", 563200},
            {"truck_min_z", 409600},
            {"truck_max_z", 563200},
            {"enemy_min_z", 153600},
            {"enemy_max_z", 665600},
            {"ball_start_x", 204800},
            {"ball_start_z", -7680},
            {"ball_min_z", 153600},
            {"ball_max_z", 358400},
            {"road_margin", 100},
            {"ball_margin", 25600},
            {"player_first", 20},
            {"player_second", 80},
            {"player_first_radius", 30},
            {"player_second_radius", 30},
            {"enemy_first", 20},
            {"enemy_second", 80},
            {"enemy_first_radius", 30},
            {"enemy_second_radius", 30},
            {"truck_first", -20},
            {"truck_second", 80},
            {"truck_first_radius", 70},
            {"truck_second_radius", 70},
            {"ball_first", -70},
            {"ball_second", 70},
            {"ball_first_radius", 120},
            {"ball_second_radius", 200},
            {"friction_shift", 2},
            {"friction_divisor", 5},
            {"player_push", 1500},
            {"truck_push", 400},
            {"truck_burst_chance", 2000},
            {"truck_burst_frames", 8},
            {"ball_push", 300},
            {"ball_chance", 200},
            {"ball_frames", 20},
            {"enemy_speed_0", 900},
            {"enemy_speed_1", 700},
            {"enemy_speed_2", 700},
            {"flee_speed", 1200},
            {"flee_distance", 400},
            {"return_speed", 1800},
            {"leaving_speed", 3000},
            {"leaving_z", -4000},
            {"swerve_chance", 80},
            {"swerve_frames", 60},
            {"swerve_angle", 500},
            {"tilt_step", 50},
            {"tilt_return", 50},
            {"tilt_max", 500},
            {"tilt_dead", 60},
            {"tilt_shift", 4},
            {"lean_max", 16000},
            {"lean_return", 3000},
            {"lean_dead", 1000},
            {"lean_widening_shift", 9},
            {"lean_shift", 10},
            {"lean_center", 20},
            {"lean_first_frame", 1},
            {"lean_last_frame", 40},
            {"swing_frames", 30},
            {"left_hit_after", 8},
            {"left_hit_before", 20},
            {"right_hit_before", -8},
            {"right_hit_after", -22},
            {"left_angle_above", 1100},
            {"left_angle_below", 2500},
            {"right_angle_below", 900},
            {"right_angle_above", 3600},
            {"sword_reach", 150},
            {"sword_damage", 40},
            {"bump_speed", 4000},
            {"bump_damage", 1},
            {"falling_damage", 10},
            {"ball_damage", 25},
            {"hit_frames", 25},
            {"dying_frames", 50},
            {"fall_acceleration", 400},
            {"damage_truck", 300},
            {"damage_cloud", 50},
            {"score_enemy", 100},
            {"score_truck_hit", 10},
            {"corner_0", 1},
            {"corner_1", 2},
            {"corner_2", 3},
            {"corner_3", 4},
            {"eye_height", 90}, {"target_height", 100}, {"lateral_times", 3}, {"lateral_over", 2},
            {"lift_distance", 400}, {"rear_z", 400000}, {"roadside_x", 70}, {"roadside_height", 150},
            {"roadside_far", 6000}, {"roadside_near", 3000}, {"intro_path", 0}, {"intro_speed", 98304},
            {"hit_path", 1}, {"hit_speed", 32768}, {"story_camera_path", 0}, {"story_camera_speed", 65536},
            {"story_cloud_path", 0}, {"story_truck_path", 1}, {"story_ball_path", 2},
            {"story_cloud_x", -25600}, {"story_cloud_z", 256000}, {"story_truck_x", -51200},
            {"story_truck_z", 384000}, {"story_ball_x", 25600}, {"story_ball_z", 128000},
            {"story_brake_after", 20}, {"story_brake", 5}, {"story_frames", 60}, {"arcade_camera_path", 0},
            {"arcade_camera_speed", 65536}, {"arcade_brake_after", 3}, {"arcade_brake", 20},
            {"arcade_jump_frame", 4}, {"arcade_cloud_back", 5120}, {"arcade_truck_forward", 7680},
            {"arcade_frames", 40}, {"arcade_cloud_pose", 31}, {"arcade_truck_pose", 20},
            {"story_cloud_pose", 30}, {"story_truck_pose", 20}, {"cloud_pose_length", 30},
            {"truck_pose_length", 20}, {"cloud_pose_animation", 6}, {"truck_pose_animation", 1},
            {"drift_x", 512}, {"drift_z", 768}, {"steer_min", 25600}, {"steer_max", 30720},
            {"sound_motor_ball", 1}, {"sound_brake", 2}, {"sound_defeat", 3}, {"story_brake_sound", 22}, {"sound_bike_loop", 4}, {"sound_enemy_loop", 5},
            {"sound_distance_max", 90}, {"sound_silence_arcade", 25}, {"sound_silence_story", 203},
            {"sound_fade_arcade", 265}, {"sound_fade_story", 315}, {"sound_fade_time", 240}, {"sound_swing", 6}, {"sound_swing_lock", 14}, {"sound_hit", 7},
            {"sound_hit_lock", -30}, {"sound_collision", 8}, {"sound_collision_lock", 5},
            {"sound_collision_volume", 111}, {"sound_defeat_lock", 10}, {"sound_pop", 9},
            {"sound_pop_chance", 30}, {"sound_pop_wait", 3}, {"road_prebuilt", 80},
        };
        HighwayGame::Rules rules;
        for (const auto& value : values) rules.Set(value.first, value.second);
        return rules;
    }

    void Run(HighwayGame& game, const int frames, const HighwayGame::Controls& controls = {}){
        for (int i = 0; i < frames; ++ i) game.Step(controls);
    }

    /** A long chase where enemies only come when a test puts them. */
    void StartEmpty(HighwayGame& game, const int duration = 1000){
        HighwayGame::Course course;
        course.duration = duration;
        course.enemies_leave = duration;
        course.road_width = 900;
        game.Start(TestRules(), course);
        game.SetRandomSpawns(false);
    }

    int HealthLost(const HighwayGame& game, const int character){
        return TestRules().health_full - game.GetHealth(character);
    }

    /** Where Cloud starts. */
    const float START_Z = 1200;
}

BOOST_AUTO_TEST_CASE(HighwayRulesMustAllBeSet){
    HighwayGame::Rules rules;
    BOOST_CHECK(!rules.IsComplete());
    BOOST_CHECK(!rules.Set("no_such_rule", 1));
    BOOST_CHECK(TestRules().IsComplete());
}

BOOST_AUTO_TEST_CASE(HighwayEndsAfterItsDurationUnharmedWithoutEnemies){
    HighwayGame game;
    // 100 units of road, at 100/256 of a unit per frame, take 256 frames.
    StartEmpty(game, 100);
    Run(game, 255);
    BOOST_CHECK(!game.IsFinished());
    Run(game, 10);
    BOOST_CHECK(game.IsFinished());
    BOOST_CHECK_EQUAL(game.GetFrame(), 256);
    BOOST_CHECK_EQUAL(game.GetDistance(), 100);
    BOOST_CHECK_EQUAL(game.GetScore(), 0);
    for (int i = 0; i < HighwayGame::CHARACTER_COUNT; ++ i)
        BOOST_CHECK_EQUAL(game.GetHealth(i), TestRules().health_full);
}

BOOST_AUTO_TEST_CASE(HighwayEnemiesComeAfterAWhileAndLeaveAtTheEnd){
    HighwayGame game;
    HighwayGame::Course course;
    course.duration = 1000;
    course.enemies_leave = 500;
    course.road_width = 900;
    game.Start(TestRules(), course);
    Run(game, TestRules().first_spawn_frame);
    BOOST_CHECK(game.GetEnemies().empty());
    Run(game, 300);
    BOOST_CHECK(!game.GetEnemies().empty());
    BOOST_CHECK_LE(static_cast<int>(game.GetEnemies().size()), +HighwayGame::ENEMY_SLOTS);
    // 500 units of road take 1280 frames, and leaving takes them a few more.
    Run(game, 1100);
    BOOST_CHECK(game.GetEnemies().empty());
}

BOOST_AUTO_TEST_CASE(HighwayEnemyRidesIntoTheTruckAndHurtsAPassenger){
    HighwayGame game;
    StartEmpty(game);
    BOOST_REQUIRE(game.AddEnemy(2, 1, 200, 600));
    BOOST_CHECK(!game.AddEnemy(2, 1, 200, 600));
    // Cloud stays out of the way on the other side.
    HighwayGame::Controls away;
    away.left = true;
    Run(game, 300, away);
    int lost = 0;
    for (int i = 1; i < HighwayGame::CHARACTER_COUNT; ++ i) lost += HealthLost(game, i);
    BOOST_CHECK_GT(lost, 0);
    BOOST_CHECK_EQUAL(lost % TestRules().damage_truck, 0);
    BOOST_CHECK_EQUAL(HealthLost(game, 0), 0);
}

BOOST_AUTO_TEST_CASE(HighwaySwordKnocksDownAnEnemyBesideCloudAndScores){
    for (const bool left : {true, false}){
        HighwayGame game;
        StartEmpty(game);
        HighwayGame::Controls controls;
        controls.slash_left = left;
        controls.slash_right = !left;
        // The sword hits from the 11th frame of the swing. The enemy comes up beside Cloud just then.
        Run(game, 10, controls);
        BOOST_REQUIRE(game.AddEnemy(0, 1, left ? -120.0f : 120.0f, START_Z));
        // The swing is in its part that hits, and it reaches the enemy, which is not a collision.
        bool in_window = false;
        bool reached = false;
        bool collided = false;
        for (int i = 0; i < 8; ++ i){
            game.Step({});
            in_window = in_window || game.GetEvents().swing_window;
            reached = reached || game.GetEvents().sword_hit;
            collided = collided || game.GetEvents().collided;
        }
        BOOST_CHECK(in_window);
        BOOST_CHECK(reached);
        BOOST_CHECK(!collided);
        BOOST_CHECK_EQUAL(game.GetScore(), TestRules().score_enemy);
        Run(game, TestRules().dying_frames);
        BOOST_CHECK(game.GetEnemies().empty());
    }
}

BOOST_AUTO_TEST_CASE(HighwaySwordMissesTheOtherSide){
    HighwayGame game;
    StartEmpty(game);
    HighwayGame::Controls controls;
    controls.slash_left = true;
    Run(game, 10, controls);
    BOOST_REQUIRE(game.AddEnemy(0, 1, 120, START_Z));
    Run(game, 8);
    BOOST_REQUIRE_EQUAL(game.GetEnemies().size(), 1u);
    BOOST_CHECK_EQUAL(game.GetEnemies().front().health, 50);
}

BOOST_AUTO_TEST_CASE(HighwayRidingIntoAnEnemyHurtsCloud){
    HighwayGame game;
    StartEmpty(game);
    BOOST_REQUIRE(game.AddEnemy(1, 1, 0, START_Z));
    game.Step({});
    BOOST_CHECK(game.GetEvents().collided);
    BOOST_CHECK(!game.GetEvents().sword_hit);
    BOOST_CHECK_EQUAL(HealthLost(game, 0), TestRules().damage_cloud);
    BOOST_CHECK_EQUAL(game.GetEnemies().front().health, 49);
}

BOOST_AUTO_TEST_CASE(HighwayHoldingTheButtonSwingsAgain){
    HighwayGame game;
    StartEmpty(game);
    HighwayGame::Controls slash;
    slash.slash_right = true;
    game.Step(slash);
    BOOST_CHECK_EQUAL(game.GetSwingSide(), 1);
    Run(game, TestRules().swing_frames, slash);
    BOOST_CHECK_EQUAL(game.GetSwingSide(), 1);
    Run(game, TestRules().swing_frames);
    BOOST_CHECK_EQUAL(game.GetSwingSide(), 0);
}

BOOST_AUTO_TEST_CASE(HighwayKeepsCloudOnTheRoad){
    HighwayGame game;
    StartEmpty(game);
    // The road is 900 wide.
    BOOST_CHECK_EQUAL(game.GetRoadLimit(), 350);
    HighwayGame::Controls controls;
    controls.right = true;
    controls.back = true;
    Run(game, 200, controls);
    BOOST_CHECK_EQUAL(game.GetPlayer().x, 350);
    BOOST_CHECK_EQUAL(game.GetPlayer().z, 600);
}

BOOST_AUTO_TEST_CASE(HighwayMotorBallComesFromBehindAndHitsTheTruck){
    HighwayGame game;
    HighwayGame::Course course;
    course.duration = 2000;
    course.enemies_leave = 2000;
    course.motor_ball = 10;
    course.road_width = 900;
    game.Start(TestRules(), course);
    game.SetRandomSpawns(false);
    BOOST_CHECK(game.GetMotorBall() == nullptr);
    // Cloud keeps to one side of it.
    HighwayGame::Controls away;
    away.left = true;
    Run(game, 30, away);
    BOOST_REQUIRE(game.GetMotorBall() != nullptr);
    BOOST_CHECK_LE(game.GetMotorBall()->x, game.GetRoadLimit() - 100);
    Run(game, 1500, away);
    int lost = 0;
    for (int i = 1; i < HighwayGame::CHARACTER_COUNT; ++ i) lost += HealthLost(game, i);
    BOOST_CHECK_GT(lost, 0);
}

BOOST_AUTO_TEST_CASE(HighwayCloudLeansTheWayHeSteers){
    HighwayGame game;
    StartEmpty(game);
    BOOST_CHECK_EQUAL(game.GetLeanFrame(), -1);
    HighwayGame::Controls controls;
    controls.right = true;
    Run(game, 20, controls);
    BOOST_CHECK_EQUAL(game.GetLeanFrame(), TestRules().lean_last_frame);
    controls.right = false;
    controls.left = true;
    Run(game, 40, controls);
    BOOST_CHECK_EQUAL(game.GetLeanFrame(), 1);
    Run(game, 20);
    BOOST_CHECK_EQUAL(game.GetLeanFrame(), -1);
}

namespace{

    /** A chase that goes into its ending after 10 units of road, with paths of four frames. */
    void StartEnding(HighwayGame& game, const bool arcade, const HighwayGame::Rules& rules = TestRules()){
        HighwayGame::Course course;
        course.duration = 10;
        course.enemies_leave = 5;
        course.road_width = 900;
        course.ending = 10;
        course.arcade = arcade;
        if (arcade) course.steer = 5;
        // x, y and z of each frame, in halves of a unit.
        course.paths = {
          {0, 0, 0, 20, 0, 40, 40, 0, 80, 60, 0, 120},
          {0, 0, 0, -20, 0, 0, -40, 0, 0, -60, 0, 0},
          {0, 0, 0, 0, 0, 10, 0, 0, 20, 0, 0, 30}
        };
        game.Start(rules, course);
        game.SetRandomSpawns(false);
    }
}

BOOST_AUTO_TEST_CASE(HighwayStoryEndsWithItsScene){
    HighwayGame game;
    StartEnding(game, false);
    // 10 units of road take 26 frames, and the ending starts with the next one.
    Run(game, 26);
    BOOST_CHECK(!game.IsEnding());
    HighwayGame::Controls controls;
    controls.right = true;
    game.Step(controls);
    BOOST_CHECK(game.GetEvents().ending_started);
    BOOST_REQUIRE(game.GetMotorBall() != nullptr);
    // They are where their paths say, mirrored across the road, whatever is held.
    BOOST_CHECK_EQUAL(game.GetPlayer().x, -100);
    BOOST_CHECK_EQUAL(game.GetPlayer().z, 1000);
    BOOST_CHECK_EQUAL(game.GetTruck().x, -200);
    BOOST_CHECK_EQUAL(game.GetMotorBall()->z, 500);
    BOOST_CHECK_EQUAL(game.GetCloudPose(), -1);
    game.Step(controls);
    BOOST_CHECK_EQUAL(game.GetPlayer().x, -110);
    BOOST_CHECK_EQUAL(game.GetPlayer().z, 1020);
    BOOST_CHECK_EQUAL(game.GetTruck().x, -190);
    // A path ends a frame before its last one, and then they pose.
    game.Step(controls);
    BOOST_CHECK_EQUAL(game.GetPlayer().z - game.GetRules().drift_z / 256, 1040);
    BOOST_CHECK_EQUAL(game.GetCloudPose(), 1);
    BOOST_CHECK_EQUAL(game.GetTruckPose(), 1);
    Run(game, 20);
    BOOST_CHECK(game.GetSpeed() < TestRules().road_speed);
    // It stops, and the ending takes its frames whatever the distance.
    Run(game, 36);
    BOOST_CHECK(!game.IsFinished());
    BOOST_CHECK_EQUAL(game.GetSpeed(), 0);
    game.Step(controls);
    BOOST_CHECK(game.IsFinished());
    BOOST_CHECK_EQUAL(game.GetCloudPose(), 29);
    BOOST_CHECK_EQUAL(game.GetTruck().x, -180);
}

BOOST_AUTO_TEST_CASE(HighwayArcadeEndsWithCloudAtASide){
    HighwayGame game;
    StartEnding(game, true);
    Run(game, 26);
    const float truck = game.GetTruck().z;
    HighwayGame::Controls slash;
    slash.slash_right = true;
    slash.left = true;
    game.Step(slash);
    BOOST_CHECK(game.IsEnding());
    BOOST_CHECK_EQUAL(game.GetSwingSide(), 0);
    BOOST_CHECK_EQUAL(game.GetCloudPose(), 0);
    Run(game, 39, slash);
    BOOST_CHECK(game.IsFinished());
    BOOST_CHECK_EQUAL(game.GetSpeed(), 0);
    // Cloud has gone to the right of the road, and the truck forward.
    BOOST_CHECK_GT(game.GetPlayer().x, 0);
    BOOST_CHECK_GT(game.GetTruck().z, truck);
}

BOOST_AUTO_TEST_CASE(HighwayEndingSilencesTheBrakesAtItsFrame){
    for (const bool arcade : {true, false}){
        HighwayGame game;
        HighwayGame::Rules rules = TestRules();
        // Long enough for the sounds to end before it does.
        rules.Set("story_frames", 400);
        rules.Set("arcade_frames", 400);
        StartEnding(game, arcade, rules);
        int started = -1;
        int silenced = -1;
        int faded = -1;
        int silences = 0;
        int fades = 0;
        for (int step = 0; step < 500 && !game.IsFinished(); ++ step){
            game.Step({});
            if (game.GetEvents().ending_started) started = step;
            if (game.GetEvents().silenced){
                silenced = step;
                ++ silences;
            }
            if (game.GetEvents().faded){
                faded = step;
                ++ fades;
            }
        }
        // Each once, and a fixed number of frames after the ending starts (arcade and story).
        BOOST_CHECK_EQUAL(silences, 1);
        BOOST_CHECK_EQUAL(silenced - started, arcade ? 25 : 203);
        BOOST_CHECK_EQUAL(fades, 1);
        BOOST_CHECK_EQUAL(faded - started, arcade ? 265 : 315);
    }
}

BOOST_AUTO_TEST_CASE(HighwayEndingGoesSomeWayFurther){
    // 4 frames at 100, then 80, 60, 40 and 20 until it stops.
    BOOST_CHECK_EQUAL(HighwayGame::EndingLength(TestRules(), true), 600 / 256 + 1);
}

BOOST_AUTO_TEST_CASE(HighwayTellsWhenAnEnemyIsDefeated){
    HighwayGame game;
    StartEmpty(game);
    BOOST_REQUIRE(game.AddEnemy(0, 0, -200, 1200));
    HighwayGame::Controls slash;
    slash.slash_left = true;
    bool defeated = false;
    bool among_others = false;
    for (int i = 0; i < 400 && !defeated; ++ i){
        game.Step(slash);
        defeated = game.GetEvents().enemy_defeated;
        among_others = among_others || game.GetEvents().enemy_defeated_among_others;
    }
    // The only one there is isn't shown by the camera.
    if (defeated) BOOST_CHECK(!among_others);
}
