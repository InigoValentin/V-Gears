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
#include "EngineHost.h"
#include "PlainEntity.h"
#include "engine/entity/EntityTrigger.h"
#include "engine/entity/EntityTriggers.h"
#include "engine/script/ScriptManager.h"

namespace{

    typedef std::vector<std::string> List;

    std::vector<std::string>& recorded = EngineHost::Recorded();

    ScriptManager& Scripts(){return *EngineHost::Get().scripts;}

    // Gives an entity of the scripts the functions that note their own name.
    void DefineScripts(const std::string& name, const std::vector<std::string>& functions){
        std::string table = "EntityContainer." + name + " = {";
        for (const std::string& function : functions)
            table += function + " = function(self) record('" + name + "." + function + "') end, ";
        Scripts().RunString(table + "}");
        Scripts().AddEntity(ScriptManager::ENTITY, name, nullptr);
    }

    void RunScripts(int cycles = 4){
        for (int i = 0; i < cycles; ++ i) Scripts().Update(ScriptManager::ENTITY);
    }

    struct Fixture{

        Fixture(): node(EngineHost::Get().ogre->scene->getRootSceneNode()->createChildSceneNode()), player("player", node){
            recorded.clear();
        }

        ~Fixture(){
            for (const std::string& name : names) Scripts().RemoveEntity(ScriptManager::ENTITY, name);
        }

        PlainEntity* AddEntity(const std::string& name, const Ogre::Vector3& position, const std::vector<std::string>& functions = {}){
            PlainEntity* entity = new PlainEntity(
              name, EngineHost::Get().ogre->scene->getRootSceneNode()->createChildSceneNode()
            );
            entity->SetPosition(position);
            owned.emplace_back(entity);
            entities.push_back(entity);
            if (!functions.empty()){
                DefineScripts(name, functions);
                names.push_back(name);
            }
            return entity;
        }

        Ogre::SceneNode* node;
        PlainEntity player;
        EntityTriggers triggers;
        std::vector<std::unique_ptr<PlainEntity>> owned;
        std::vector<Entity*> entities;
        std::vector<std::string> names;
    };

}

BOOST_AUTO_TEST_CASE(TestEntityTriggersInteractionPicksTheEntityTheCharacterFaces){
    // The maximum angle is 90 degrees, and no candidate yet.
    const float max_angle = 90.0f;
    const float no_distance = 1000.0f;
    BOOST_CHECK(EntityTriggers::IsBetterInteractionTarget(30.0f, 1.0f, max_angle, no_distance));
    // Facing the character more directly is better, whatever the order.
    BOOST_CHECK(EntityTriggers::IsBetterInteractionTarget(5.0f, 1.0f, 30.0f, 1.0f));
    BOOST_CHECK(!EntityTriggers::IsBetterInteractionTarget(30.0f, 1.0f, 5.0f, 1.0f));
    // A candidate further from the front than the best one is not better.
    BOOST_CHECK(!EntityTriggers::IsBetterInteractionTarget(120.0f, 1.0f, max_angle, no_distance));
    // The same angle: the nearest wins, and the first one is kept on a tie.
    BOOST_CHECK(EntityTriggers::IsBetterInteractionTarget(10.0f, 0.5f, 10.0f, 1.0f));
    BOOST_CHECK(!EntityTriggers::IsBetterInteractionTarget(10.0f, 1.0f, 10.0f, 0.5f));
    BOOST_CHECK(!EntityTriggers::IsBetterInteractionTarget(10.0f, 1.0f, 10.0f, 1.0f));

    // Two characters side by side, in the list order Jessie then Wedge: facing Jessie must
    // choose Jessie, and facing Wedge must choose Wedge.
    const float jessie_angle_facing_jessie = 4.0f;
    const float wedge_angle_facing_jessie = 40.0f;
    float best_angle = max_angle;
    float best_distance = no_distance;
    int chosen = -1;
    const float angles[] = {jessie_angle_facing_jessie, wedge_angle_facing_jessie};
    for (int i = 0; i < 2; ++i){
        if (EntityTriggers::IsBetterInteractionTarget(angles[i], 0.2f, best_angle, best_distance)){
            best_angle = angles[i];
            best_distance = 0.2f;
            chosen = i;
        }
    }
    BOOST_CHECK_EQUAL(chosen, 0);
}

BOOST_AUTO_TEST_CASE(TestEntityTriggersLinesTriggerEvenIfAScriptZeroedTheRadius){
    // A script sets the radius of the player to zero while a scene plays: lines must still work.
    BOOST_CHECK_CLOSE(EntityTriggers::Reach(0.0f), 0.21f, 0.01f);
    BOOST_CHECK_CLOSE(EntityTriggers::Reach(0.005f), 0.21f, 0.01f);
    // A radius that a script chose is respected.
    BOOST_CHECK_CLOSE(EntityTriggers::Reach(0.265625f), 0.265625f, 0.01f);
    BOOST_CHECK_CLOSE(EntityTriggers::Reach(0.078125f), 0.078125f, 0.01f);
}

BOOST_FIXTURE_TEST_SUITE(TestEntityTriggersWithScripts, Fixture)

BOOST_AUTO_TEST_CASE(ALineIsApproachedCrossedAndLeft){
    // The line goes along the X axis and the player looks at it from the side of the positive Y.
    EntityTrigger line("line");
    line.SetPoints(Ogre::Vector3(-5, 0, 0), Ogre::Vector3(5, 0, 0));
    line.SetEnabled(true);
    DefineScripts("line", {"on_approach", "on_cross", "on_near", "on_near_once", "on_leave"});
    names.push_back("line");
    std::vector<EntityTrigger*> lines{&line};
    player.SetSolidRadius(2);
    player.SetRotation(Ogre::Degree(0));

    // Far away nothing happens.
    player.SetPosition(Ogre::Vector3(0, 10, 0));
    triggers.CheckLines(&player, Ogre::Vector3(0, 9, 0), lines);
    RunScripts();
    BOOST_CHECK(recorded.empty());
    BOOST_CHECK(!line.CheckApproached());

    // Reaching it moving makes it approached, and the scripts of the touch run.
    player.SetPosition(Ogre::Vector3(0, 1.5f, 0));
    triggers.CheckLines(&player, Ogre::Vector3(0, 1.0f, 0), lines);
    BOOST_CHECK(line.CheckApproached());
    RunScripts();
    BOOST_CHECK(std::find(recorded.begin(), recorded.end(), "line.on_approach") != recorded.end());
    BOOST_CHECK(std::find(recorded.begin(), recorded.end(), "line.on_near_once") != recorded.end());

    // Touching the line with the centre crosses it, once.
    recorded.clear();
    player.SetPosition(Ogre::Vector3(0, 0.5f, 0));
    triggers.CheckLines(&player, Ogre::Vector3(0, 0.4f, 0), lines);
    triggers.CheckLines(&player, Ogre::Vector3(0, 0.3f, 0), lines);
    RunScripts();
    BOOST_CHECK_EQUAL(std::count(recorded.begin(), recorded.end(), "line.on_cross"), 1);
    BOOST_CHECK(line.CheckCrossed());

    // Going away makes it leave, and then everything starts again.
    recorded.clear();
    player.SetPosition(Ogre::Vector3(0, 3, 0));
    triggers.CheckLines(&player, Ogre::Vector3(0, 3.1f, 0), lines);
    RunScripts();
    BOOST_CHECK(std::find(recorded.begin(), recorded.end(), "line.on_leave") != recorded.end());
    BOOST_CHECK(!line.CheckApproached());
    BOOST_CHECK(!line.CheckCrossed());
}

BOOST_AUTO_TEST_CASE(ADisabledLineDoesNothing){
    EntityTrigger line("off");
    line.SetPoints(Ogre::Vector3(-5, 0, 0), Ogre::Vector3(5, 0, 0));
    line.SetEnabled(false);
    DefineScripts("off", {"on_approach"});
    names.push_back("off");
    std::vector<EntityTrigger*> lines{&line};
    player.SetSolidRadius(2);
    player.SetPosition(Ogre::Vector3(0, 1.5f, 0));
    triggers.CheckLines(&player, Ogre::Vector3(0, 1.0f, 0), lines);
    RunScripts();
    BOOST_CHECK(recorded.empty());
    BOOST_CHECK(!line.CheckApproached());
}

BOOST_AUTO_TEST_CASE(AStandingPlayerDoesNotApproachALine){
    EntityTrigger line("still");
    line.SetPoints(Ogre::Vector3(-5, 0, 0), Ogre::Vector3(5, 0, 0));
    line.SetEnabled(true);
    DefineScripts("still", {"on_approach"});
    names.push_back("still");
    std::vector<EntityTrigger*> lines{&line};
    player.SetSolidRadius(2);
    player.SetPosition(Ogre::Vector3(0, 1.5f, 0));
    triggers.CheckLines(&player, player.GetPosition(), lines);
    BOOST_CHECK(!line.CheckApproached());
}

BOOST_AUTO_TEST_CASE(ContactsRunScript2OncePerTouch){
    player.SetSolid(true);
    player.SetSolidRadius(1);
    player.SetHeight(2);
    player.SetPosition(Ogre::Vector3(0, 0, 0));
    PlainEntity* wall = AddEntity("wall", Ogre::Vector3(1.5f, 0, 0), {"script_2"});
    wall->SetSolid(true);
    wall->SetSolidRadius(1);
    wall->SetHeight(2);
    triggers.CheckContacts(&player, false, entities);
    triggers.CheckContacts(&player, false, entities);
    RunScripts();
    BOOST_CHECK((recorded == List{"wall.script_2"}));
    // Going away and coming back touches again.
    recorded.clear();
    wall->SetPosition(Ogre::Vector3(10, 0, 0));
    triggers.CheckContacts(&player, false, entities);
    wall->SetPosition(Ogre::Vector3(1.5f, 0, 0));
    triggers.CheckContacts(&player, false, entities);
    RunScripts();
    BOOST_CHECK((recorded == List{"wall.script_2"}));
    // The script locks the player. When it ends and the player is still touching, it doesn't run
    // again (the man of mrkt2 asked to stay again and again).
    recorded.clear();
    triggers.CheckContacts(&player, true, entities);
    triggers.CheckContacts(&player, false, entities);
    RunScripts();
    BOOST_CHECK(recorded.empty());
    // A touch that starts while the player is locked doesn't run the script either, but after
    // going away it is a new touch.
    wall->SetPosition(Ogre::Vector3(10, 0, 0));
    triggers.CheckContacts(&player, false, entities);
    wall->SetPosition(Ogre::Vector3(1.5f, 0, 0));
    triggers.CheckContacts(&player, true, entities);
    triggers.CheckContacts(&player, false, entities);
    RunScripts();
    BOOST_CHECK(recorded.empty());
    wall->SetPosition(Ogre::Vector3(10, 0, 0));
    triggers.CheckContacts(&player, false, entities);
    wall->SetPosition(Ogre::Vector3(1.5f, 0, 0));
    triggers.CheckContacts(&player, false, entities);
    RunScripts();
    BOOST_CHECK((recorded == List{"wall.script_2"}));
}

BOOST_AUTO_TEST_CASE(ContactsIgnoreWhatIsNotSolidOrIsTheSameHeightApart){
    player.SetSolid(true);
    player.SetSolidRadius(1);
    player.SetHeight(2);
    PlainEntity* ghost = AddEntity("ghost", Ogre::Vector3(0.5f, 0, 0), {"script_2"});
    ghost->SetSolidRadius(1);
    ghost->SetHeight(2);
    PlainEntity* high = AddEntity("high", Ogre::Vector3(0.5f, 0, 20), {"script_2"});
    high->SetSolid(true);
    high->SetSolidRadius(1);
    high->SetHeight(2);
    triggers.CheckContacts(&player, false, entities);
    RunScripts();
    BOOST_CHECK(recorded.empty());
}

BOOST_AUTO_TEST_CASE(FieldInteractionPicksTheEntityInFront){
    player.SetSolidRadius(1);
    player.SetHeight(2);
    player.SetPosition(Ogre::Vector3(0, 0, 0));
    // The player looks at the negative Y when its rotation is 0.
    player.SetRotation(Ogre::Degree(0));
    PlainEntity* front = AddEntity("front", Ogre::Vector3(0, -1.5f, 0), {"on_interact"});
    front->SetTalkable(true);
    front->SetTalkRadius(2);
    front->SetHeight(2);
    PlainEntity* behind = AddEntity("behind", Ogre::Vector3(0, 1.0f, 0), {"on_interact"});
    behind->SetTalkable(true);
    behind->SetTalkRadius(2);
    behind->SetHeight(2);
    triggers.Interact(&player, entities, false);
    RunScripts();
    BOOST_CHECK((recorded == List{"front.on_interact"}));
}

BOOST_AUTO_TEST_CASE(FieldInteractionWithoutTargetsDoesNothing){
    player.SetSolidRadius(1);
    PlainEntity* far = AddEntity("far", Ogre::Vector3(0, -50, 0), {"on_interact"});
    far->SetTalkable(true);
    far->SetTalkRadius(2);
    triggers.Interact(&player, entities, false);
    RunScripts();
    BOOST_CHECK(recorded.empty());
}

BOOST_AUTO_TEST_CASE(InteractionWithAnEntityWithoutTheScriptIsLogged){
    player.SetSolidRadius(1);
    player.SetHeight(2);
    PlainEntity* mute = AddEntity("mute", Ogre::Vector3(0, -1.5f, 0), {"other"});
    mute->SetTalkable(true);
    mute->SetTalkRadius(2);
    mute->SetHeight(2);
    triggers.Interact(&player, entities, false);
    RunScripts();
    BOOST_CHECK(recorded.empty());
}

BOOST_AUTO_TEST_CASE(WorldMapInteractionUsesTheXZPlaneAndTheHeightInY){
    player.SetSolidRadius(1);
    player.SetHeight(2);
    player.SetPosition(Ogre::Vector3(0, 0, 0));
    PlainEntity* near = AddEntity("near", Ogre::Vector3(1, 0, 1), {"on_interact"});
    near->SetTalkable(true);
    near->SetTalkRadius(2);
    near->SetHeight(2);
    PlainEntity* above = AddEntity("above", Ogre::Vector3(0.5f, 10, 0.5f), {"on_interact"});
    above->SetTalkable(true);
    above->SetTalkRadius(2);
    above->SetHeight(2);
    triggers.Interact(&player, entities, true);
    RunScripts();
    BOOST_CHECK((recorded == List{"near.on_interact"}));
}

BOOST_AUTO_TEST_CASE(InteractionWithLinesOnlyRunsTheApproachedOnes){
    EntityTrigger approached("approached");
    approached.SetEnabled(true);
    approached.SetApproached(true);
    EntityTrigger away("away");
    away.SetEnabled(true);
    DefineScripts("approached", {"on_interact"});
    DefineScripts("away", {"on_interact"});
    names.push_back("approached");
    names.push_back("away");
    triggers.InteractWithLines({&approached, &away});
    RunScripts();
    BOOST_CHECK((recorded == List{"approached.on_interact"}));
}

BOOST_AUTO_TEST_CASE(ThePlayerIsNearASlipLineWithinItsReachOfIt){
    // ff7.exe 0x637a2b: only enabled lines with SLIP on, and between the ends of the line.
    EntityTrigger line("slip");
    line.SetPoints(Ogre::Vector3(-5, 0, 0), Ogre::Vector3(5, 0, 0));
    line.SetEnabled(true);
    std::vector<EntityTrigger*> lines{&line};
    player.SetSolidRadius(2);
    player.SetPosition(Ogre::Vector3(0, 1, 0));
    BOOST_CHECK(!EntityTriggers::NearSlipLine(&player, lines));
    line.SetSlip(true);
    BOOST_CHECK(EntityTriggers::NearSlipLine(&player, lines));
    player.SetPosition(Ogre::Vector3(0, 10, 0));
    BOOST_CHECK(!EntityTriggers::NearSlipLine(&player, lines));
    player.SetPosition(Ogre::Vector3(0, 1, 0));
    line.SetEnabled(false);
    BOOST_CHECK(!EntityTriggers::NearSlipLine(&player, lines));
}

BOOST_AUTO_TEST_SUITE_END()
