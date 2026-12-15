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
#include "engine/entity/Entity.h"
#include "engine/entity/EntityManager.h"
#include "engine/entity/EntityModel.h"
#include "engine/entity/EntityPoint.h"
#include "engine/entity/Walkmesh.h"
#include "formats/field/WalkmeshTriangle.h"

namespace{

    // The field that the tests start from: empty, and empty again when the test ends.
    struct Fixture{

        Fixture(): host(EngineHost::Get()), entities(*host.entities){entities.ClearField();}

        ~Fixture(){entities.ClearField();}

        // A walkmesh of one big triangle on the plane z=0.
        void AddWalkmesh(){
            WalkmeshTriangle triangle;
            triangle.a = Ogre::Vector3(-50, -50, 0);
            triangle.b = Ogre::Vector3(50, -50, 0);
            triangle.c = Ogre::Vector3(0, 50, 0);
            entities.GetWalkmesh()->AddTriangle(triangle);
        }

        // Runs the update of the frames of a duration.
        void Run(const int frames, const float seconds = 0.1f){
            for (int i = 0; i < frames; ++ i){
                host.timer->AddTime(seconds);
                entities.Update();
            }
        }

        EngineHost::Host& host;
        EntityManager& entities;
    };

}

BOOST_FIXTURE_TEST_SUITE(TestEntityManager, Fixture)

BOOST_AUTO_TEST_CASE(EntitiesAreFoundByNameIndexAndCharacter){
    entities.AddEntity("Cloud", "model.mesh", Ogre::Vector3(1, 2, 3), Ogre::Degree(90), 5);
    Entity* cloud = entities.GetEntity("Cloud");
    BOOST_REQUIRE(cloud != nullptr);
    BOOST_CHECK_EQUAL(cloud->GetName(), "Cloud");
    BOOST_CHECK_EQUAL(cloud->GetPosition(), Ogre::Vector3(1, 2, 3));
    BOOST_CHECK_CLOSE(cloud->GetRotation().valueDegrees(), 90.0f, 0.001f);
    BOOST_CHECK(entities.GetEntityFromIndex(5) == cloud);
    BOOST_CHECK(entities.GetEntityFromIndex(6) == nullptr);
    BOOST_CHECK(entities.GetEntity("Nobody") == nullptr);
    BOOST_CHECK(entities.ScriptGetEntity("Cloud") == cloud);
    BOOST_CHECK(entities.GetEntityFromCharacterId(0) == nullptr);
    entities.SetEntityToCharacter("Cloud", 0);
    BOOST_CHECK(entities.GetEntityFromCharacterId(0) == cloud);
    BOOST_CHECK(cloud->IsCharacter());
}

BOOST_AUTO_TEST_CASE(ScriptAddEntityTakesTheSameValues){
    entities.ScriptAddEntity("Barret", "model.mesh", 4, 5, 6, 180, 2);
    Entity* barret = entities.GetEntity("Barret");
    BOOST_REQUIRE(barret != nullptr);
    BOOST_CHECK_EQUAL(barret->GetPosition(), Ogre::Vector3(4, 5, 6));
    BOOST_CHECK_CLOSE(barret->GetRotation().valueDegrees(), 180.0f, 0.001f);
}

BOOST_AUTO_TEST_CASE(PointsAreKeptByName){
    BOOST_CHECK(entities.ScriptGetEntityPoint("door") == nullptr);
    entities.AddEntityPoint("door", Ogre::Vector3(1, 2, 3), 90.0f);
    BOOST_CHECK(entities.ScriptGetEntityPoint("door") != nullptr);
    BOOST_CHECK(entities.ScriptGetEntityPoint("window") == nullptr);
}

BOOST_AUTO_TEST_CASE(TriggersAndScriptsAreNotModelEntities){
    entities.AddEntityTrigger("gate", Ogre::Vector3(0, 0, 0), Ogre::Vector3(1, 0, 0), true);
    entities.AddEntityScript("director");
    BOOST_CHECK(entities.GetEntity("gate") == nullptr);
    BOOST_CHECK(entities.GetEntity("director") == nullptr);
    Run(2);
}

BOOST_AUTO_TEST_CASE(ClearFieldRemovesEverything){
    entities.AddEntity("Cloud", "model.mesh", Ogre::Vector3(0, 0, 0), Ogre::Degree(0), 1);
    entities.AddEntityPoint("door", Ogre::Vector3(0, 0, 0), 0);
    entities.ScriptSetPlayerEntity("Cloud");
    entities.ScriptPlayerLock(true);
    entities.ClearField();
    BOOST_CHECK(entities.GetEntity("Cloud") == nullptr);
    BOOST_CHECK(entities.ScriptGetEntityPoint("door") == nullptr);
    BOOST_CHECK(entities.ScriptGetPlayerEntity() == nullptr);
    BOOST_CHECK(!entities.IsPlayerLocked());
}

BOOST_AUTO_TEST_CASE(PlayerCanBeSetAndUnset){
    entities.AddEntity("Cloud", "model.mesh", Ogre::Vector3(0, 0, 0), Ogre::Degree(0), 1);
    BOOST_CHECK(entities.ScriptGetPlayerEntity() == nullptr);
    entities.ScriptSetPlayerEntity("Cloud");
    BOOST_CHECK(entities.ScriptGetPlayerEntity() == entities.GetEntity("Cloud"));
    entities.ScriptUnsetPlayerEntity();
    BOOST_CHECK(entities.ScriptGetPlayerEntity() == nullptr);
}

BOOST_AUTO_TEST_CASE(PlayerLockIsKept){
    BOOST_CHECK(!entities.IsPlayerLocked());
    entities.ScriptPlayerLock(true);
    BOOST_CHECK(entities.IsPlayerLocked());
    entities.ScriptPlayerLock(false);
    BOOST_CHECK(!entities.IsPlayerLocked());
}

BOOST_AUTO_TEST_CASE(RandomEncountersCanBeSwitched){
    entities.SetRandomEncounters(false);
    entities.SetRandomEncounters(true);
    entities.ClearEncounterTables();
}

BOOST_AUTO_TEST_CASE(ScriptedMoveWalksToThePosition){
    AddWalkmesh();
    entities.AddEntity("Cloud", "model.mesh", Ogre::Vector3(0, 0, 0), Ogre::Degree(0), 1);
    Entity* cloud = entities.GetEntity("Cloud");
    cloud->SetMoveTriangleId(0);
    cloud->SetMoveAutoSpeed(10.0f);
    cloud->ScriptMoveToPosition(5.0f, 0.0f);
    Run(30);
    BOOST_CHECK_CLOSE(cloud->GetPosition().x, 5.0f, 1.0f);
    BOOST_CHECK_SMALL(cloud->GetPosition().y, 0.01f);
    BOOST_CHECK(!cloud->IsScriptedMove());
}

BOOST_AUTO_TEST_CASE(EntityWithoutMoveStaysStill){
    AddWalkmesh();
    entities.AddEntity("Cloud", "model.mesh", Ogre::Vector3(3, 3, 0), Ogre::Degree(0), 1);
    Run(10);
    BOOST_CHECK_EQUAL(entities.GetEntity("Cloud")->GetPosition(), Ogre::Vector3(3, 3, 0));
}

BOOST_AUTO_TEST_SUITE_END()

namespace{

    // Two triangles that make a square of 20x20 (the diagonal is the shared edge), with walls on the other edges.
    struct SquareFixture : Fixture{

        SquareFixture(){
            // The triangles of the game go clockwise: the points on the outside of an edge are the ones on its left.
            WalkmeshTriangle first;
            first.a = Ogre::Vector3(0, 0, 0);
            first.b = Ogre::Vector3(0, 20, 0);
            first.c = Ogre::Vector3(20, 0, 0);
            first.access_side[1] = 1;
            WalkmeshTriangle second;
            second.a = Ogre::Vector3(20, 0, 0);
            second.b = Ogre::Vector3(0, 20, 0);
            second.c = Ogre::Vector3(20, 20, 0);
            second.access_side[0] = 0;
            entities.GetWalkmesh()->AddTriangle(first);
            entities.GetWalkmesh()->AddTriangle(second);
        }

        Entity* Add(const std::string& name, const float x, const float y, const int triangle, const int index){
            entities.AddEntity(name, "model.mesh", Ogre::Vector3(x, y, 0), Ogre::Degree(0), index);
            Entity* entity = entities.GetEntity(name);
            entity->SetMoveTriangleId(triangle);
            entity->SetMoveAutoSpeed(10.0f);
            return entity;
        }
    };

}

BOOST_FIXTURE_TEST_SUITE(TestEntityManagerWalking, SquareFixture)

BOOST_AUTO_TEST_CASE(AScriptedWalkCrossesToTheNextTriangle){
    Entity* walker = Add("walker", 2, 2, 0, 1);
    walker->ScriptMoveToPosition(15, 15);
    Run(60);
    BOOST_CHECK_CLOSE(walker->GetPosition().x, 15.0f, 1.0f);
    BOOST_CHECK_CLOSE(walker->GetPosition().y, 15.0f, 1.0f);
    BOOST_CHECK_EQUAL(walker->GetMoveTriangleId(), 1);
    BOOST_CHECK(!walker->IsScriptedMove());
}

BOOST_AUTO_TEST_CASE(AnEntityIsPlacedOnTheWalkmeshWhenItWalks){
    entities.AddEntity("placed", "model.mesh", Ogre::Vector3(3, 3, 0), Ogre::Degree(0), 1);
    Entity* placed = entities.GetEntity("placed");
    placed->SetMoveAutoSpeed(10.0f);
    BOOST_CHECK_EQUAL(placed->GetMoveTriangleId(), -1);
    placed->ScriptMoveToPosition(5, 5);
    Run(10);
    BOOST_CHECK_EQUAL(placed->GetMoveTriangleId(), 0);
    BOOST_CHECK_CLOSE(placed->GetPosition().x, 5.0f, 1.0f);
}

BOOST_AUTO_TEST_CASE(AnEntityOutsideTheWalkmeshCannotWalk){
    entities.AddEntity("lost", "model.mesh", Ogre::Vector3(100, 100, 0), Ogre::Degree(0), 1);
    Entity* lost = entities.GetEntity("lost");
    lost->SetMoveAutoSpeed(10.0f);
    lost->ScriptMoveToPosition(105, 105);
    Run(5);
    BOOST_CHECK_EQUAL(lost->GetMoveTriangleId(), -1);
}

BOOST_AUTO_TEST_CASE(WallsStopAWalkThatIsNotScripted){
    Entity* walker = Add("walker", 15, 10, 1, 1);
    walker->SetMovePosition(Ogre::Vector3(40, 10, 0));
    walker->SetState(Entity::WALKMESH);
    Run(40);
    BOOST_CHECK_LE(walker->GetPosition().x, 20.0f);
    BOOST_CHECK_GT(walker->GetPosition().x, 17.0f);
}

BOOST_AUTO_TEST_CASE(SolidEntitiesAreWalkedAround){
    Entity* walker = Add("walker", 2, 4, 0, 1);
    walker->SetSolid(true);
    walker->SetSolidRadius(1.0f);
    Entity* block = Add("block", 8, 4, 0, 2);
    block->SetSolid(true);
    block->SetSolidRadius(1.5f);
    walker->SetMovePosition(Ogre::Vector3(14, 4, 0));
    walker->SetState(Entity::WALKMESH);
    // It goes around the other entity: it never gets inside of it, and it reaches the other side.
    float closest = 100.0f;
    for (int i = 0; i < 80; ++ i){
        Run(1);
        const Ogre::Vector3 position = walker->GetPosition();
        closest = std::min(closest, std::sqrt((position.x - 8.0f) * (position.x - 8.0f) + (position.y - 4.0f) * (position.y - 4.0f)));
    }
    BOOST_CHECK_GT(closest, 1.0f);
    BOOST_CHECK_GT(walker->GetPosition().x, 12.0f);
}

BOOST_AUTO_TEST_CASE(LinearMovementGoesToTheEnd){
    Entity* mover = Add("mover", 2, 2, 0, 1);
    mover->SetLinear(Ogre::Vector3(15, 15, 0), LM_LEFT_TO_RIGHT, "", 0, 1);
    // A linear movement goes 1.2 units each second.
    Run(40);
    BOOST_CHECK_CLOSE(mover->GetPosition().x, 2.0f + 4.0f * 1.2f * 13.0f / std::sqrt(2.0f * 13.0f * 13.0f), 1.0f);
    Run(130);
    BOOST_CHECK_CLOSE(mover->GetPosition().x, 15.0f, 5.0f);
    BOOST_CHECK(mover->GetState() != Entity::LINEAR);
}

BOOST_AUTO_TEST_CASE(JumpMovementGoesToTheEnd){
    Entity* jumper = Add("jumper", 2, 2, 0, 1);
    jumper->SetJump(Ogre::Vector3(15, 15, 0), 1.0f, 1);
    BOOST_CHECK(jumper->GetState() == Entity::JUMP);
    Run(30);
    BOOST_CHECK_CLOSE(jumper->GetPosition().x, 15.0f, 5.0f);
    BOOST_CHECK(jumper->GetState() != Entity::JUMP);
}

BOOST_AUTO_TEST_CASE(OffsetAndTurnAreStepped){
    Entity* actor = Add("actor", 5, 5, 0, 1);
    actor->ScriptOffsetToPosition(0, 0, 2, AT_LINEAR, 1.0f);
    actor->ScriptTurnToDirection(180, TD_DIRECT, AT_LINEAR, 1.0f);
    Run(20);
    BOOST_CHECK(actor->GetOffsetType() == AT_NONE);
    BOOST_CHECK(actor->GetTurnType() == AT_NONE);
    BOOST_CHECK_CLOSE(actor->GetRotation().valueDegrees(), 180.0f, 1.0f);
}

BOOST_AUTO_TEST_CASE(ATurnWaitsTwoFramesBeforeItMoves){
    Entity* actor = Add("actor", 5, 5, 0, 1);
    actor->ScriptTurnToDirection(180, TD_DIRECT, AT_LINEAR, 1.0f);
    Run(2);
    BOOST_CHECK_SMALL(actor->GetRotation().valueDegrees(), 0.001f);
    Run(1);
    BOOST_CHECK(actor->GetRotation().valueDegrees() > 1.0f);
}

BOOST_AUTO_TEST_CASE(HeightOfTheWalkmeshIsKnown){
    BOOST_CHECK_EQUAL(entities.GetTriangleHeight(0, 2, 2, -5.0f), 0.0f);
    BOOST_CHECK_EQUAL(entities.GetTriangleHeight(9, 2, 2, -5.0f), -5.0f);
}

BOOST_AUTO_TEST_SUITE_END()

#include "engine/config/ConfigVar.h"
#include "engine/script/ScriptManager.h"

extern ConfigVar cv_debug_entity;

namespace{

    // Entities with scripts that wait for what the entity does (the "sync" functions), in the square of before.
    struct SyncFixture : SquareFixture{

        SyncFixture(){EngineHost::Recorded().clear();}

        ~SyncFixture(){
            for (const std::string& name : names) host.scripts->RemoveEntity(ScriptManager::ENTITY, name);
        }

        // Adds an entity that has a script made of the Lua code: it is called "run" and has `e` as its entity.
        Entity* AddWithScript(const std::string& name, const std::string& code, const float x, const float y){
            host.scripts->RunString("EntityContainer." + name + " = {run = function(self) local e = self.entity " + code + " end}");
            Entity* entity = Add(name, x, y, 0, static_cast<int>(names.size()) + 1);
            names.push_back(name);
            host.scripts->ScriptRequest(ScriptManager::ENTITY, name.c_str(), "run", 1);
            return entity;
        }

        // Frames of the game: the scripts and then the entities.
        void Play(const int frames, const float seconds = 0.1f){
            for (int i = 0; i < frames; ++ i){
                host.scripts->Update(ScriptManager::ENTITY);
                Run(1, seconds);
            }
        }

        std::vector<std::string> names;
    };

    typedef std::vector<std::string> List;

}

BOOST_FIXTURE_TEST_SUITE(TestEntitySync, SyncFixture)

BOOST_AUTO_TEST_CASE(MoveSyncWaitsForTheWalk){
    Entity* walker = AddWithScript("Walker", "e:move_to_position(10, 2) e:move_sync() record('arrived')", 2, 2);
    Play(3);
    BOOST_CHECK(EngineHost::Recorded().empty());
    Play(30);
    BOOST_CHECK((EngineHost::Recorded() == List{"arrived"}));
    BOOST_CHECK_CLOSE(walker->GetPosition().x, 10.0f, 1.0f);
}

BOOST_AUTO_TEST_CASE(LinearSyncWaitsForTheMovement){
    Entity* mover = AddWithScript("Mover", "e:linear_to_position(4.4, 2, 0, Entity.LEFT_TO_RIGHT, '', 0, 0) e:linear_sync() record('arrived')", 2, 2);
    Play(5);
    BOOST_CHECK(EngineHost::Recorded().empty());
    BOOST_CHECK(mover->GetState() == Entity::LINEAR);
    Play(30);
    BOOST_CHECK((EngineHost::Recorded() == List{"arrived"}));
}

BOOST_AUTO_TEST_CASE(JumpSyncWaitsForTheLanding){
    AddWithScript("Jumper", "e:jump_to_position(8, 8, 0, 0.5, 0) e:jump_sync() record('landed')", 2, 2);
    Play(2);
    BOOST_CHECK(EngineHost::Recorded().empty());
    Play(20);
    BOOST_CHECK((EngineHost::Recorded() == List{"landed"}));
}

BOOST_AUTO_TEST_CASE(JumpToAnUnknownHeightTakesTheOneOfTheWalkmesh){
    Entity* jumper = AddWithScript("Jumper", "e:jump_to_position(8, 8, -1, 0.5, 1) e:jump_sync() record('landed')", 2, 2);
    Play(20);
    BOOST_CHECK((EngineHost::Recorded() == List{"landed"}));
    BOOST_CHECK_SMALL(jumper->GetPosition().z, 0.5f);
}

BOOST_AUTO_TEST_CASE(OffsetSyncWaitsForTheOffsetAndDoesNotWaitWithoutOne){
    AddWithScript("Offsetter", "e:offset_sync() record('no offset') e:offset_to_position(0, 0, 2, Entity.LINEAR, 0.3) e:offset_sync() record('offset done')", 5, 5);
    Play(2);
    BOOST_CHECK((EngineHost::Recorded() == List{"no offset"}));
    Play(10);
    BOOST_CHECK((EngineHost::Recorded() == List{"no offset", "offset done"}));
}

BOOST_AUTO_TEST_CASE(AnInstantOffsetReplacesTheOneThatRuns){
    Entity* actor = Add("actor", 5, 5, 0, 1);
    actor->ScriptOffsetToPosition(0, 0, 5, AT_LINEAR, 10.0f);
    // An offset of the type "none" is instant.
    actor->ScriptOffsetToPosition(1, 1, 1, AT_NONE, 0.0f);
    BOOST_CHECK(actor->GetOffsetType() == AT_NONE);
    BOOST_CHECK_EQUAL(actor->GetOffset(), Ogre::Vector3(1, 1, 1));
}

BOOST_AUTO_TEST_CASE(TurnSyncWaitsForTheTurn){
    Entity* actor = AddWithScript("Turner", "e:turn_to_direction(90, Entity.DIRECT, Entity.LINEAR, 0.3) e:turn_sync() record('turned')", 5, 5);
    Play(2);
    BOOST_CHECK(EngineHost::Recorded().empty());
    Play(10);
    BOOST_CHECK((EngineHost::Recorded() == List{"turned"}));
    BOOST_CHECK_CLOSE(actor->GetRotation().valueDegrees(), 90.0f, 1.0f);
}

BOOST_AUTO_TEST_CASE(AnEntityThatFollowsAnotherOneKeepsItsDestination){
    Entity* follower = Add("follower", 2, 2, 0, 1);
    Entity* leader = Add("leader", 10, 10, 1, 2);
    leader->SetSolidRadius(1.0f);
    follower->SetSolidRadius(1.0f);
    follower->ScriptMoveToEntity(leader);
    leader->SetPosition(Ogre::Vector3(12, 12, 0));
    follower->Update();
    BOOST_CHECK_EQUAL(follower->GetMoveStopDistance(), 2.0f);
    // And one that turns to another one looks at it as it moves.
    follower->ScriptTurnToEntity(leader, TD_DIRECT, 0.5f);
    leader->SetPosition(Ogre::Vector3(2, 12, 0));
    follower->Update();
    BOOST_CHECK(follower->GetTurnType() != AT_NONE);
    BOOST_CHECK(follower->GetTurnDirectionEnd().valueDegrees() != 0.0f);
}

BOOST_AUTO_TEST_CASE(DebugInformationIsDrawnForEachState){
    Entity* entity = Add("debugged", 5, 5, 0, 1);
    entity->SetSolid(true);
    entity->SetTalkable(true);
    entity->SetDebugHidden(false);
    cv_debug_entity.SetS("1");
    entity->UpdateDebug(true);
    cv_debug_entity.SetS("2");
    entity->SetState(Entity::NONE);
    entity->UpdateDebug(false);
    entity->ScriptMoveToPosition(8, 8);
    entity->UpdateDebug(false);
    entity->SetLinear(Ogre::Vector3(9, 9, 0), LM_LEFT_TO_RIGHT, "", 0, 1);
    entity->UpdateDebug(false);
    entity->UnsetLinear();
    entity->SetJump(Ogre::Vector3(9, 9, 0), 1.0f, 1);
    entity->UpdateDebug(false);
    entity->SetDebugHidden(true);
    entity->UpdateDebug(false);
    cv_debug_entity.SetS("0");
    entities.UpdateDebug();
    cv_debug_entity.SetS("2");
    entities.UpdateDebug();
    cv_debug_entity.SetS("0");
}

BOOST_AUTO_TEST_SUITE_END()

namespace{

    // The entity manager in the module of a battle or the world map, and in the field again at the end.
    struct ModuleFixture : Fixture{

        ~ModuleFixture(){
            entities.ClearBattle();
            entities.ClearWorld();
            entities.SetFieldModule();
        }
    };

}

BOOST_FIXTURE_TEST_SUITE(TestEntityManagerModules, ModuleFixture)

BOOST_AUTO_TEST_CASE(BattleEntitiesAreOnlyAddedInBattle){
    entities.SetBattleModule();
    entities.AddEntity("Enemy", "model.mesh", Ogre::Vector3(1, 2, 3), Ogre::Degree(90), Ogre::Vector3::UNIT_SCALE, Ogre::Quaternion::IDENTITY, 3);
    entities.AddEntity("Ally", "model.mesh", Ogre::Vector3(4, 5, 6), Ogre::Degree(0), 4);
    BOOST_CHECK(entities.GetEntityFromIndex(3) != nullptr);
    BOOST_CHECK(entities.GetEntityFromIndex(3) == entities.GetEntity("Enemy"));
    host.timer->AddTime(0.1f);
    entities.Update();
    entities.UpdateDebug();
    entities.OnResize();
    entities.RemoveBattleEntity("Ally");
    entities.RemoveBattleEntity("Nobody");
    entities.Update();
    entities.ClearBattle();
}

BOOST_AUTO_TEST_CASE(TheBackgroundOfABattleIsAnEntityWithAnotherModule){
    // Not in the field.
    entities.SetBackground3D("early", "model.mesh");
    entities.SetBattleModule();
    entities.SetBackground3D("arena", "model.mesh");
    host.timer->AddTime(0.1f);
    entities.Update();
    entities.UpdateDebug();
    entities.ClearBattle();
    entities.Update();
}

BOOST_AUTO_TEST_CASE(WorldEntitiesAreAddedAndRemovedByName){
    // Not in the world map module.
    BOOST_CHECK(entities.AddWorldMapEntity("early", "model.mesh", Ogre::Vector3::ZERO, Ogre::Degree(0), Ogre::Vector3::UNIT_SCALE, "WORLD_MODELS") == nullptr);
    entities.SetWorldModule();
    EntityModel* first = entities.AddWorldMapEntity("Chocobo", "model.mesh", Ogre::Vector3(1, 2, 3), Ogre::Degree(0), Ogre::Vector3::UNIT_SCALE, "WORLD_MODELS");
    BOOST_REQUIRE(first != nullptr);
    BOOST_CHECK(entities.AddWorldMapEntity("Chocobo", "model.mesh", Ogre::Vector3::ZERO, Ogre::Degree(0), Ogre::Vector3::UNIT_SCALE, "WORLD_MODELS") == nullptr);
    BOOST_CHECK(entities.GetEntity("Chocobo") == static_cast<Entity*>(first));
    host.timer->AddTime(0.1f);
    entities.Update();
    entities.UpdateDebug();
    entities.RemoveWorldMapEntity("Nobody");
    entities.RemoveWorldMapEntity("Chocobo");
    BOOST_CHECK(entities.GetEntity("Chocobo") == nullptr);
    // Not in the field either.
    entities.SetFieldModule();
    entities.RemoveWorldMapEntity("Chocobo");
}

BOOST_AUTO_TEST_CASE(TheWorldPositionIsBlockedBySolidEntitiesAtTheSameHeight){
    entities.SetWorldModule();
    EntityModel* wall = entities.AddWorldMapEntity("Wall", "model.mesh", Ogre::Vector3(10, 0, 10), Ogre::Degree(0), Ogre::Vector3::UNIT_SCALE, "WORLD_MODELS");
    EntityModel* walker = entities.AddWorldMapEntity("Walker", "model.mesh", Ogre::Vector3(0, 0, 0), Ogre::Degree(0), Ogre::Vector3::UNIT_SCALE, "WORLD_MODELS");
    wall->SetSolid(true);
    wall->SetSolidRadius(2);
    wall->SetHeight(4);
    walker->SetSolid(true);
    walker->SetSolidRadius(1);
    walker->SetHeight(2);
    // The world map has the height in Y.
    BOOST_CHECK(entities.IsWorldPositionBlocked(walker, Ogre::Vector3(10, 1, 11)));
    BOOST_CHECK(!entities.IsWorldPositionBlocked(walker, Ogre::Vector3(10, 10, 11)));
    BOOST_CHECK(!entities.IsWorldPositionBlocked(walker, Ogre::Vector3(30, 1, 30)));
    BOOST_CHECK(!entities.IsWorldPositionBlocked(nullptr, Ogre::Vector3(10, 1, 11)));
    wall->SetSolid(false);
    BOOST_CHECK(!entities.IsWorldPositionBlocked(walker, Ogre::Vector3(10, 1, 11)));
    entities.SetFieldModule();
    BOOST_CHECK(!entities.IsWorldPositionBlocked(walker, Ogre::Vector3(10, 1, 11)));
    entities.SetWorldModule();
    entities.ClearWorld();
}

BOOST_AUTO_TEST_SUITE_END()

#include "engine/input/InputManager.h"

namespace{

    // A player on the square, that the keys of the game move.
    struct PlayerFixture : SquareFixture{

        PlayerFixture(){
            host.input->Reset();
            // What the scripts of other tests may have changed.
            entities.SetPlayerDefaultRun(false);
            entities.ScriptSetPlayerSpeedScale(1.0f);
            entities.ScriptSetPaused(false);
            player = Add("Cloud", 10, 5, 0, 1);
            entities.ScriptSetPlayerEntity("Cloud");
            player->SetSolid(true);
            player->SetSolidRadius(0.3f);
            entities.GetBackground2D()->ScriptAutoScrollToEntity(nullptr);
        }

        ~PlayerFixture(){
            host.input->Reset();
            entities.ScriptSetPaused(false);
        }

        void Key(const char* name, const VGears::EventType type = VGears::ET_KEY_REPEAT){
            VGears::Event event(type);
            event.event = name;
            entities.Input(event);
        }

        Entity* player = nullptr;
    };

}

BOOST_FIXTURE_TEST_SUITE(TestEntityManagerPlayer, PlayerFixture)

BOOST_AUTO_TEST_CASE(TheDirectionKeysMoveThePlayer){
    const Ogre::Vector3 start = player->GetPosition();
    Key("walk_right");
    Run(1);
    BOOST_CHECK(player->GetPosition().x > start.x);
    BOOST_CHECK_CLOSE(player->GetPosition().y, start.y, 1.0f);
    const float step = player->GetPosition().x - start.x;
    // Left, up and down.
    Key("walk_left");
    Run(1);
    BOOST_CHECK_CLOSE(player->GetPosition().x, start.x, 1.0f);
    Key("walk_up");
    Run(1);
    BOOST_CHECK(player->GetPosition().y > start.y);
    Key("walk_down");
    Run(1);
    BOOST_CHECK_CLOSE(player->GetPosition().y, start.y, 1.0f);
    // Running is four times faster.
    const Ogre::Vector3 before = player->GetPosition();
    Key("walk_right");
    Key("run");
    Run(1);
    BOOST_CHECK_CLOSE(player->GetPosition().x - before.x, step * 4.0f, 5.0f);
    // The default can be the run.
    entities.SetPlayerDefaultRun(true);
    const Ogre::Vector3 before_default = player->GetPosition();
    Key("walk_left");
    Run(1);
    // (The key of the run inverts it, so now it runs without the key.)
    BOOST_CHECK_CLOSE(before_default.x - player->GetPosition().x, step * 4.0f, 5.0f);
    entities.SetPlayerDefaultRun(false);
}

BOOST_AUTO_TEST_CASE(ADiagonalIsNotFasterThanAStraightMove){
    const Ogre::Vector3 start = player->GetPosition();
    Key("walk_right");
    Run(1);
    const float straight = (player->GetPosition() - start).length();
    const Ogre::Vector3 diagonal_start = player->GetPosition();
    Key("walk_right");
    Key("walk_up");
    Run(1);
    BOOST_CHECK_CLOSE((player->GetPosition() - diagonal_start).length(), straight, 5.0f);
}

BOOST_AUTO_TEST_CASE(ALockedOrPausedPlayerDoesNotMove){
    const Ogre::Vector3 start = player->GetPosition();
    entities.ScriptPlayerLock(true);
    Key("walk_right");
    Run(1);
    entities.ScriptPlayerLock(false);
    entities.ScriptSetPaused(true);
    Key("walk_right");
    entities.ScriptSetPaused(false);
    Run(1);
    BOOST_CHECK_EQUAL(player->GetPosition(), start);
}

BOOST_AUTO_TEST_CASE(TheSpeedScaleChangesTheStep){
    const Ogre::Vector3 start = player->GetPosition();
    Key("walk_right");
    Run(1);
    const float normal = player->GetPosition().x - start.x;
    entities.ScriptSetPlayerSpeedScale(2.0f);
    const float before = player->GetPosition().x;
    Key("walk_right");
    Run(1);
    BOOST_CHECK_CLOSE(player->GetPosition().x - before, normal * 2.0f, 5.0f);
    entities.ScriptSetPlayerSpeedScale(1.0f);
}

BOOST_AUTO_TEST_CASE(KeysHeldFromTheWorldMapAreIgnoredUntilTheyAreReleased){
    host.input->BindGameEvent("walk_left", ButtonList{OIS::KC_LEFT});
    host.input->ButtonPressed(OIS::KC_LEFT, 0, true);
    entities.ScriptPlacePlayerAtFieldEntry(10, 5, 0, 90);
    const Ogre::Vector3 start = player->GetPosition();
    Key("walk_left");
    Run(1);
    BOOST_CHECK_EQUAL(player->GetPosition(), start);
    host.input->ButtonPressed(OIS::KC_LEFT, 0, false);
    Key("walk_left");
    Run(1);
    BOOST_CHECK(player->GetPosition().x < start.x);
}

BOOST_AUTO_TEST_CASE(PlacingThePlayerAtTheEntryUsesTheTriangleAndTheDirection){
    entities.ScriptPlacePlayerAtFieldEntry(3, 4, 1, 180);
    BOOST_CHECK_EQUAL(player->GetMoveTriangleId(), 1);
    BOOST_CHECK_CLOSE(player->GetRotation().valueDegrees(), 180.0f, 1.0f);
    BOOST_CHECK_CLOSE(player->GetPosition().x, 3.0f, 0.1f);
    // A triangle that does not exist is the first one.
    entities.ScriptPlacePlayerAtFieldEntry(3, 4, 99, 0);
    BOOST_CHECK_EQUAL(player->GetMoveTriangleId(), 0);
    entities.ScriptPlacePlayerAtFieldEntry(3, 4, -1, 0);
    BOOST_CHECK_EQUAL(player->GetMoveTriangleId(), 0);
    // Without a player nothing happens.
    entities.ScriptUnsetPlayerEntity();
    entities.ScriptPlacePlayerAtFieldEntry(1, 1, 0, 0);
}

BOOST_AUTO_TEST_CASE(ANewPlayerWithoutPositionTakesThePlaceOfTheOldOne){
    entities.AddEntity("Dressed", "model.mesh", Ogre::Vector3::ZERO, Ogre::Degree(0), 7);
    player->SetRotation(Ogre::Degree(45));
    entities.ScriptSetPlayerEntity("Dressed");
    Entity* dressed = entities.GetEntity("Dressed");
    BOOST_CHECK(entities.ScriptGetPlayerEntity() == dressed);
    BOOST_CHECK_EQUAL(dressed->GetPosition().x, 10.0f);
    BOOST_CHECK_CLOSE(dressed->GetRotation().valueDegrees(), 45.0f, 1.0f);
    // The player is not talkable.
    BOOST_CHECK(!dressed->IsTalkable());
    // An unknown name changes nothing.
    entities.ScriptSetPlayerEntity("Nobody");
    BOOST_CHECK(entities.ScriptGetPlayerEntity() == dressed);
}

BOOST_AUTO_TEST_CASE(PlayerFunctionsAreRefusedInBattle){
    entities.SetBattleModule();
    entities.ScriptSetPlayerEntity("Cloud");
    entities.ScriptPlayerLock(true);
    entities.SetPlayerMoveRotation(Ogre::Radian(1.0f));
    BOOST_CHECK(entities.ScriptGetPlayerEntity() == nullptr);
    entities.ScriptUnsetPlayerEntity();
    // Back to the field without clearing it.
    entities.SetPreviousModule();
    BOOST_CHECK(entities.ScriptGetPlayerEntity() == player);
    BOOST_CHECK(!entities.IsPlayerLocked());
}

BOOST_AUTO_TEST_CASE(TheConfirmKeyLooksForSomebodyToTalkTo){
    Key("CONFIRM", VGears::ET_KEY_PRESS);
    Run(1);
}

BOOST_AUTO_TEST_CASE(WithoutAPlayerTheControlGoesToTheEntityThatLetsGoOfIt){
    entities.ScriptUnsetPlayerEntity();
    host.scripts->RunString("EntityContainer.Guard = {run = function(self) record('unlocked') end}");
    entities.ScriptPlayerLock(true);
    entities.ScriptPlayerLock(false);
    BOOST_CHECK(entities.ScriptGetPlayerEntity() == nullptr);
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_CASE(TestEntityManagerTheScrollStopsDuringAMovieUnlessItIsTheBackground){
    // ff7.exe 0x643e3c.
    BOOST_CHECK(!EntityManager::IsScrollStopped(false, false));
    BOOST_CHECK(EntityManager::IsScrollStopped(true, false));
    BOOST_CHECK(!EntityManager::IsScrollStopped(true, true));
}
