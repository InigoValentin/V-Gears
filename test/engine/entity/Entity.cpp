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

namespace{

    // The entity and the scene node that holds it. The tests of this file do not need the entity manager to know it.
    struct Fixture{

        Fixture(): node(EngineHost::Get().ogre->scene->getRootSceneNode()->createChildSceneNode()),
          entity("tester", node){}

        Ogre::SceneNode* node;
        PlainEntity entity;
    };

}

BOOST_FIXTURE_TEST_SUITE(TestEntity, Fixture)

BOOST_AUTO_TEST_CASE(NameAndDefaults){
    BOOST_CHECK_EQUAL(entity.GetName(), "tester");
    BOOST_CHECK(entity.GetState() == Entity::NONE);
    BOOST_CHECK(!entity.IsCharacter());
    BOOST_CHECK(!entity.IsSolid());
    BOOST_CHECK(!entity.IsTalkable());
    BOOST_CHECK(entity.GetOffsetType() == AT_NONE);
    BOOST_CHECK(entity.GetTurnType() == AT_NONE);
    BOOST_CHECK(!entity.IsScriptedMove());
}

BOOST_AUTO_TEST_CASE(PositionMovesTheNode){
    entity.SetPosition(Ogre::Vector3(1, 2, 3));
    BOOST_CHECK_EQUAL(entity.GetPosition(), Ogre::Vector3(1, 2, 3));
    entity.ScriptSetPosition(4, 5, 6);
    BOOST_CHECK_EQUAL(entity.GetPosition(), Ogre::Vector3(4, 5, 6));
    entity.ScriptSetPositionXY(7, 8);
    BOOST_CHECK_EQUAL(entity.GetPosition(), Ogre::Vector3(7, 8, 6));
    entity.ScriptMoveBy(1, 1, 1);
    BOOST_CHECK_EQUAL(entity.GetPosition(), Ogre::Vector3(8, 9, 7));
}

BOOST_AUTO_TEST_CASE(RotationIsKeptInDegrees){
    entity.SetRotation(Ogre::Degree(90));
    BOOST_CHECK_CLOSE(entity.GetRotation().valueDegrees(), 90.0f, 0.001f);
    entity.ScriptSetRotation(45);
    BOOST_CHECK_CLOSE(entity.ScriptGetRotation(), 45.0f, 0.001f);
}

BOOST_AUTO_TEST_CASE(CollisionSettings){
    entity.SetSolidRadius(1.5f);
    entity.SetTalkRadius(3.0f);
    entity.SetHeight(2.0f);
    entity.SetSolid(true);
    entity.SetTalkable(true);
    BOOST_CHECK_EQUAL(entity.GetSolidRadius(), 1.5f);
    BOOST_CHECK_EQUAL(entity.GetTalkRadius(), 3.0f);
    BOOST_CHECK_EQUAL(entity.GetHeight(), 2.0f);
    BOOST_CHECK(entity.IsSolid());
    BOOST_CHECK(entity.IsTalkable());
    entity.SetIndex(7);
    BOOST_CHECK_EQUAL(entity.GetIndex(), 7);
}

BOOST_AUTO_TEST_CASE(CharacterId){
    entity.SetCharacter(3);
    BOOST_CHECK(entity.IsCharacter());
    BOOST_CHECK_EQUAL(entity.GetCharacterId(), 3);
}

BOOST_AUTO_TEST_CASE(MoveSettings){
    entity.SetMoveAutoSpeed(2.5f);
    BOOST_CHECK_EQUAL(entity.GetMoveAutoSpeed(), 2.5f);
    entity.SetMoveTriangleId(4);
    BOOST_CHECK_EQUAL(entity.GetMoveTriangleId(), 4);
    entity.SetMoveAutoRotation(false);
    BOOST_CHECK(!entity.GetMoveAutoRotation());
    entity.SetMoveAutoAnimation(false);
    BOOST_CHECK(!entity.GetMoveAutoAnimation());
    entity.SetMoveAnimations("walk", "run");
    BOOST_CHECK_EQUAL(entity.GetMoveAnimationWalkName(), "walk");
    BOOST_CHECK_EQUAL(entity.GetMoveAnimationRunName(), "run");
}

BOOST_AUTO_TEST_CASE(ScriptedMoveGoesToTheWalkmesh){
    entity.ScriptMoveToPosition(2, 3);
    BOOST_CHECK(entity.GetState() == Entity::WALKMESH);
    BOOST_CHECK(entity.IsScriptedMove());
    BOOST_CHECK_EQUAL(entity.GetMoveStopDistance(), 0.0f);
}

BOOST_AUTO_TEST_CASE(MoveToEntityStopsAtTheSumOfTheRadii){
    PlainEntity other("other", EngineHost::Get().ogre->scene->getRootSceneNode()->createChildSceneNode());
    other.SetPosition(Ogre::Vector3(5, 5, 0));
    other.SetSolidRadius(2);
    entity.SetSolidRadius(1);
    entity.ScriptMoveToEntity(&other);
    BOOST_CHECK(entity.GetState() == Entity::WALKMESH);
    BOOST_CHECK_EQUAL(entity.GetMoveStopDistance(), 3.0f);
}

BOOST_AUTO_TEST_CASE(LinearMovementIsSetAndUnset){
    entity.SetPosition(Ogre::Vector3(1, 1, 1));
    entity.SetLinear(Ogre::Vector3(5, 5, 5), LM_LEFT_TO_RIGHT, "", 0, 2);
    BOOST_CHECK(entity.GetState() == Entity::LINEAR);
    BOOST_CHECK(entity.GetLinearMovement() == LM_LEFT_TO_RIGHT);
    BOOST_CHECK_EQUAL(entity.GetLinearStart(), Ogre::Vector3(1, 1, 1));
    BOOST_CHECK_EQUAL(entity.GetLinearEnd(), Ogre::Vector3(5, 5, 5));
    BOOST_CHECK_EQUAL(entity.GetLinearDestTriangle(), 2);
    entity.UnsetLinear();
    BOOST_CHECK(entity.GetState() != Entity::LINEAR);
}

BOOST_AUTO_TEST_CASE(ScriptsSeeTheDestinationTriangleOfALinearMoveUntilTheEntityMovesAgain){
    // The ladder of rcktbas1 gives a destination triangle that is not the one at the end, and the script that goes to the
    // other map checks it. The movement may have placed the entity on another triangle.
    entity.SetPosition(Ogre::Vector3(1, 1, 1));
    entity.SetLinear(Ogre::Vector3(5, 5, 5), LM_DOWN_TO_UP, "", 0, 151);
    entity.UnsetLinear();
    entity.SetMoveTriangleId(43);
    BOOST_CHECK_EQUAL(entity.GetMoveTriangleId(), 43);
    BOOST_CHECK_EQUAL(entity.ScriptGetMoveTriangleId(), 151);
    entity.ClearScriptTriangle();
    BOOST_CHECK_EQUAL(entity.ScriptGetMoveTriangleId(), 43);
}

BOOST_AUTO_TEST_CASE(JumpIsSetAndUnset){
    entity.SetPosition(Ogre::Vector3(1, 1, 1));
    entity.SetJump(Ogre::Vector3(3, 3, 3), 2.0f, 5);
    BOOST_CHECK(entity.GetState() == Entity::JUMP);
    BOOST_CHECK_EQUAL(entity.GetJumpStart(), Ogre::Vector3(1, 1, 1));
    BOOST_CHECK_EQUAL(entity.GetJumpSeconds(), 2.0f);
    BOOST_CHECK_EQUAL(entity.GetJumpDestTriangle(), 5);
    entity.SetJumpCurrentSeconds(0.5f);
    BOOST_CHECK_EQUAL(entity.GetJumpCurrentSeconds(), 0.5f);
    entity.UnsetJump();
    BOOST_CHECK(entity.GetState() != Entity::JUMP);
}

BOOST_AUTO_TEST_CASE(TurnIsSetAndUnset){
    entity.SetRotation(Ogre::Degree(10));
    entity.SetTurn(Ogre::Degree(100), nullptr, TD_DIRECT, AT_LINEAR, 2.0f);
    BOOST_CHECK(entity.GetTurnType() == AT_LINEAR);
    BOOST_CHECK_EQUAL(entity.GetTurnSeconds(), 2.0f);
    BOOST_CHECK_CLOSE(entity.GetTurnDirectionStart().valueDegrees(), 10.0f, 0.001f);
    BOOST_CHECK_CLOSE(entity.GetTurnDirectionEnd().valueDegrees(), 100.0f, 0.001f);
    entity.SetTurnCurrentSeconds(1.0f);
    BOOST_CHECK_EQUAL(entity.GetTurnCurrentSeconds(), 1.0f);
    entity.UnsetTurn();
    BOOST_CHECK(entity.GetTurnType() == AT_NONE);
}

BOOST_AUTO_TEST_CASE(OffsetIsSetAndUnset){
    entity.ScriptOffsetToPosition(1, 2, 3, AT_SMOOTH, 4.0f);
    BOOST_CHECK(entity.GetOffsetType() == AT_SMOOTH);
    BOOST_CHECK_EQUAL(entity.GetOffsetSeconds(), 4.0f);
    entity.SetOffsetCurrentSeconds(1.0f);
    BOOST_CHECK_EQUAL(entity.GetOffsetCurrentSeconds(), 1.0f);
    entity.UnsetOffset();
    BOOST_CHECK(entity.GetOffsetType() == AT_NONE);
}

BOOST_AUTO_TEST_SUITE_END()
