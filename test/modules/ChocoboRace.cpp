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
#include "modules/minigame/ChocoboRace.h"

using VGears::ChocoboRace;

namespace{

    /** A straight track along -z, with guides 100 units apart and 600 wide, and a lane in the middle. */
    ChocoboRace::Config StraightTrack(const int guides = 300){
        ChocoboRace::Config config;
        for (int i = 0; i < guides; ++ i){
            ChocoboRace::Guide guide;
            guide.left = {300, 0, -100 * i};
            guide.right = {-300, 0, -100 * i};
            guide.lane = {128, 128, 128, 128};
            config.guides.push_back(guide);
        }
        ChocoboRace::ClassStats stats;
        stats.dash_base = 3000;
        stats.dash_range = 500;
        stats.run_base = 2500;
        stats.run_range = 300;
        config.classes.push_back(stats);
        config.sprint_guide = 100;
        return config;
    }

    ChocoboRace::PlayerStats Player(){return ChocoboRace::PlayerStats();}

    int RunUntilPlayerFinishes(ChocoboRace& race, const ChocoboRace::Input& input){
        for (int i = 0; i < 30 * 600 && !race.PlayerFinished(); ++ i) race.Tick(input);
        return race.Ticks();
    }
}

BOOST_AUTO_TEST_CASE(ChocoboRaceStartsInARowAtTheFirstGuides){
    ChocoboRace race(StraightTrack(), 1);
    race.SetPlayer(Player());
    for (int i = 0; i < ChocoboRace::RACERS; ++ i){
        BOOST_CHECK_EQUAL(race.GetRacer(i).guide, 10);
        BOOST_CHECK_EQUAL(race.GetRacer(i).position[2], -1000);
        if (i > 0) BOOST_CHECK(race.GetRacer(i).lateral > race.GetRacer(i - 1).lateral);
    }
    BOOST_CHECK(race.GetRacer(0).human);
    BOOST_CHECK(!race.GetRacer(1).human);
}

BOOST_AUTO_TEST_CASE(ChocoboRaceRacersRunForwardAndAllFinish){
    ChocoboRace race(StraightTrack(), 7);
    race.SetPlayer(Player());
    ChocoboRace::Input input;
    for (int i = 0; i < 30 * 600 && !race.AllFinished(); ++ i) race.Tick(input);
    BOOST_REQUIRE(race.AllFinished());
    std::array<bool, ChocoboRace::RACERS + 1> used{};
    for (int i = 0; i < ChocoboRace::RACERS; ++ i){
        const int place = race.Place(i);
        BOOST_REQUIRE(place >= 1 && place <= ChocoboRace::RACERS);
        BOOST_CHECK(!used[place]);
        used[place] = true;
        BOOST_CHECK(race.GetRacer(i).position[2] < -1000);
    }
}

BOOST_AUTO_TEST_CASE(ChocoboRaceIsTheSameWithTheSameSeed){
    ChocoboRace first(StraightTrack(), 3);
    ChocoboRace second(StraightTrack(), 3);
    first.SetPlayer(Player());
    second.SetPlayer(Player());
    ChocoboRace::Input input;
    for (int i = 0; i < 600; ++ i){
        first.Tick(input);
        second.Tick(input);
    }
    for (int i = 0; i < ChocoboRace::RACERS; ++ i)
        BOOST_CHECK(first.GetRacer(i).position == second.GetRacer(i).position);
}

BOOST_AUTO_TEST_CASE(ChocoboRaceTurboIsFasterAndUsesStamina){
    ChocoboRace slow(StraightTrack(), 5);
    ChocoboRace fast(StraightTrack(), 5);
    slow.SetPlayer(Player());
    fast.SetPlayer(Player());
    ChocoboRace::Input none;
    ChocoboRace::Input turbo;
    turbo.turbo = true;
    for (int i = 0; i < 90; ++ i){
        slow.Tick(none);
        fast.Tick(turbo);
    }
    BOOST_CHECK(fast.GetRacer(0).position[2] < slow.GetRacer(0).position[2]);
    BOOST_CHECK(fast.GetRacer(0).stamina < slow.GetRacer(0).stamina);
}

BOOST_AUTO_TEST_CASE(ChocoboRaceSteeringMovesTheChocoboSideways){
    ChocoboRace race(StraightTrack(), 9);
    race.SetPlayer(Player());
    ChocoboRace::Input left;
    left.left = true;
    const int before = race.GetRacer(0).lateral;
    for (int i = 0; i < 20; ++ i) race.Tick(left);
    BOOST_CHECK(race.GetRacer(0).lateral > before);
    // The lateral position of the racer is the left side, so its position goes towards x = 300.
    BOOST_CHECK(race.GetRacer(0).position[0] > race.GetRacer(1).position[0] - 600);
}

BOOST_AUTO_TEST_CASE(ChocoboRaceRacersThatAreCloseBumpAndStillFinish){
    // The racers start in a row closer than 150 units from each other, so they bump at the start.
    ChocoboRace race(StraightTrack(), 1);
    race.SetPlayer(Player());
    int bumps = 0;
    for (int i = 0; i < 90; ++ i) race.Tick(ChocoboRace::Input());
    for (int r = 0; r < ChocoboRace::RACERS; ++ r) bumps += race.GetRacer(r).bumps;
    BOOST_CHECK(bumps > 0);
    RunUntilPlayerFinishes(race, ChocoboRace::Input());
    BOOST_CHECK(race.PlayerFinished());
}

BOOST_AUTO_TEST_CASE(ChocoboRaceHoldingBrakeOrAccelerateDoesNotPileUpTheCommand){
    ChocoboRace race(StraightTrack(), 5);
    race.SetPlayer(Player());
    ChocoboRace::Input brake;
    brake.brake = true;
    for (int i = 0; i < 90; ++ i){
        race.Tick(brake);
        BOOST_CHECK(race.GetRacer(0).command >= -2);
        BOOST_CHECK(race.GetRacer(0).speed > 0);
    }
    ChocoboRace::Input accelerate;
    accelerate.accelerate = true;
    for (int i = 0; i < 90; ++ i){
        race.Tick(accelerate);
        BOOST_CHECK(race.GetRacer(0).command <= 2);
    }
}
