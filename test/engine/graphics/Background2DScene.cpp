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
#include "engine/entity/EntityManager.h"
#include "engine/graphics/Background2D.h"
#include "engine/graphics/Background2DAnimation.h"
#include "engine/script/ScriptManager.h"
#include "engine/config/ConfigVar.h"
#include "engine/entity/EntityManager.h"

extern ConfigVar cv_background2d_manual;
extern ConfigVar cv_debug_background2d;

namespace{

    // The background of the entity manager, empty at the start and at the end of each test.
    struct Fixture{

        Fixture(): host(EngineHost::Get()), background(*host.entities->GetBackground2D()){
            host.entities->ClearField();
            // A field of 640x480 pixels.
            background.SetRange(0, 0, 640, 480);
        }

        ~Fixture(){host.entities->ClearField();}

        void Run(const int frames, const float seconds = 0.1f){
            for (int i = 0; i < frames; ++ i){
                host.timer->AddTime(seconds);
                background.Update();
            }
        }

        EngineHost::Host& host;
        Background2D& background;
    };

}

BOOST_FIXTURE_TEST_SUITE(TestBackground2DInTheScene, Fixture)

BOOST_AUTO_TEST_CASE(ScrollToAPositionStartsAScroll){
    BOOST_CHECK(background.GetScrollType() == BackgroundScrollTypes::NONE);
    background.ScriptScrollToPosition(10, 20, BackgroundScrollTypes::LINEAR, 2.0f);
    BOOST_CHECK(background.GetScrollType() == BackgroundScrollTypes::LINEAR);
    BOOST_CHECK_EQUAL(background.GetScrollSeconds(), 2.0f);
    BOOST_CHECK_EQUAL(background.GetScrollPositionEnd(), Ogre::Vector2(10, 20));
    BOOST_CHECK(background.HasScrollControl());
    background.UnsetScroll();
    BOOST_CHECK(background.GetScrollType() == BackgroundScrollTypes::NONE);
}

BOOST_AUTO_TEST_CASE(ScrollSyncDoesNotWaitWithoutAScroll){
    BOOST_CHECK_EQUAL(background.ScriptScrollSync(), 1);
    background.ScriptScrollToPosition(10, 20, BackgroundScrollTypes::SMOOTH, 1.0f);
    BOOST_CHECK_EQUAL(background.ScriptScrollSync(), -1);
}

BOOST_AUTO_TEST_CASE(ScrollSettersAndGetters){
    // The scroll stays inside the range of the field: the camera is a whole screen (1280x720 here) that cannot leave it.
    background.SetScroll(Ogre::Vector2(-300, -200));
    BOOST_CHECK_EQUAL(background.GetScroll(), Ogre::Vector2(-300, -200));
    background.SetScroll(Ogre::Vector2(3, 4));
    BOOST_CHECK(background.GetScroll().x < 0 && background.GetScroll().y < 0);
    background.SetScrollCurrentSeconds(0.5f);
    BOOST_CHECK_EQUAL(background.GetScrollCurrentSeconds(), 0.5f);
}

BOOST_AUTO_TEST_CASE(OffsetMovesTheCamera){
    // The first offset only brings the camera to where the background is.
    background.SetScroll(Ogre::Vector2(-300, -200));
    background.ScriptOffset(0, 0);
    const Ogre::Vector2 before = host.camera->Get2DScroll();
    background.ScriptOffset(5, 6);
    const Ogre::Vector2 after = host.camera->Get2DScroll();
    BOOST_CHECK_CLOSE(after.x - before.x, 5.0f, 0.01f);
    BOOST_CHECK_CLOSE(after.y - before.y, 6.0f, 0.01f);
}

BOOST_AUTO_TEST_CASE(OffsetCanNotTakeTheCameraOutOfTheRange){
    // The offset moves the followed point, so at the edge of the range the camera stays where it is.
    background.SetScroll(Ogre::Vector2(3, 4));
    background.ScriptOffset(0, 0);
    const Ogre::Vector2 before = host.camera->Get2DScroll();
    background.ScriptOffset(500, 500);
    const Ogre::Vector2 after = host.camera->Get2DScroll();
    BOOST_CHECK_EQUAL(after, before);
}

BOOST_AUTO_TEST_CASE(AreasAndLayersAcceptAnyValueWithoutFailing){
    background.ScriptAreaOn(1, 0);
    background.ScriptAreaOn(1, 3);
    background.ScriptAreaOn(1, 40);
    background.ScriptAreaRoll(1, 1);
    background.ScriptAreaRoll(1, -1);
    background.ScriptAreaOff(1, 3);
    background.ScriptAreaOff(2, 3);
    background.ScriptAreaClear(1);
    background.ScriptAreaRoll(7, 1);
    background.ScriptSetLayerDepth(1, 2048);
    background.ScriptSetLayerDepth(3, 2048);
    background.ScriptSetLayerDepth(99, 2048);
    background.ScriptSetLayerScroll(1, 256, 0);
    background.ScriptSetLayerScroll(3, 256, 0);
    background.ScriptSetLayerScroll(-1, 256, 0);
    Run(3);
}

BOOST_AUTO_TEST_CASE(ShakesRunAndEnd){
    background.ScriptShake(1, 4, 2, 4, 2);
    background.ScriptShake(99, 4, 2, 4, 2);
    Run(20);
}

BOOST_AUTO_TEST_CASE(TilesCanBeAddedAndTheirUVChanged){
    background.AddTile(0, 0, 16, 16, 10.0f, 0, 0, 1, 1, VGears::B_ALPHA);
    background.AddTile(16, 0, 16, 16, 10.0f, 0, 0, 1, 1, VGears::B_ALPHA, 2, 1);
    background.UpdateTileUV(0, 0.25f, 0.25f, 0.5f, 0.5f);
    background.UpdateTileUV(99, 0, 0, 1, 1);
    background.ScriptAreaOn(2, 0);
    background.ScriptAreaOff(2, 0);
    background.Hide();
    background.Show();
    Run(1);
}

BOOST_AUTO_TEST_CASE(TileDepthIsKeptInOrder){
    const Ogre::Matrix4 projection = host.camera->GetCurrentCamera()->getProjectionMatrixWithRSDepth();
    const float near = Background2D::TileDepthToBuffer(10.0f, projection);
    const float far = Background2D::TileDepthToBuffer(200.0f, projection);
    BOOST_CHECK(near < far);
    BOOST_CHECK(Background2D::TileDepthToBuffer(127.938f, projection) < Background2D::TileDepthToBuffer(128.0f, projection));
}

BOOST_AUTO_TEST_CASE(TilesOfTheFileAreAddedWithTheirDepthAndBlending){
    VGears::Tile tile;
    tile.width = 16;
    tile.height = 16;
    tile.destination = Ogre::Vector2(0, 0);
    tile.uv = Ogre::Vector4(0, 0, 1, 1);
    tile.blending = VGears::B_ALPHA;
    // The depths: near the camera, in the usual range, and the farthest.
    for (const float depth : {0.0f, 0.5f, 10.0f, 200.0f, 4094.0f, 4095.0f, 5000.0f}){
        tile.depth = depth;
        background.AddTile(tile);
    }
    tile.blending = VGears::B_ADD;
    background.AddTile(tile);
    tile.blending = VGears::B_SUBTRACT;
    tile.area = 3;
    tile.state = 2;
    background.AddTile(tile);
    background.ScriptAreaOn(3, 1);
    background.OnResize();
    Run(1);
}

BOOST_AUTO_TEST_CASE(TilesWithTheOverloadedFunction){
    background.AddTile(Ogre::Vector2(4, 4), 8, 8, 1.0f, Ogre::Vector4(0, 0, 1, 1), VGears::B_ALPHA);
}

BOOST_AUTO_TEST_CASE(AnimationsOfTilesChangeTheirTextureAndWakeTheScripts){
    background.AddTile(0, 0, 16, 16, 1.0f, 0, 0, 0.5f, 0.5f, VGears::B_ALPHA);
    Background2DAnimation* animation = new Background2DAnimation("flow", &background, 0);
    animation->SetLength(1.0f);
    animation->AddUVKeyFrame(0.0f, Ogre::Vector4(0, 0, 0.5f, 0.5f));
    animation->AddUVKeyFrame(1.0f, 0.5f, 0.5f, 1.0f, 1.0f);
    VGears::KeyFrame frame;
    frame.time = 0.5f;
    frame.uv = Ogre::Vector4(0.25f, 0.25f, 0.75f, 0.75f);
    animation->AddUVKeyFrame(frame);
    background.AddAnimation(animation);
    BOOST_CHECK_EQUAL(animation->GetName(), "flow");
    // Nothing to wait for if it is not playing.
    BOOST_CHECK_EQUAL(background.ScriptAnimationSync("flow"), 1);
    background.ScriptPlayAnimationOnce("flow");
    BOOST_CHECK_EQUAL(background.ScriptAnimationSync("flow"), -1);
    BOOST_CHECK_EQUAL(background.ScriptAnimationSync("other"), 1);
    Run(5);
    BOOST_CHECK_CLOSE(animation->GetTime(), 0.5f, 1.0f);
    // Playing again starts it over.
    background.ScriptPlayAnimationOnce("flow");
    BOOST_CHECK_EQUAL(animation->GetTime(), 0.0f);
    Run(15);
    // It ended: the script stopped waiting and the animation is no longer played.
    BOOST_CHECK_EQUAL(background.ScriptAnimationSync("flow"), 1);
    background.ScriptPlayAnimationLooped("flow");
    Run(25);
    BOOST_CHECK_EQUAL(background.ScriptAnimationSync("flow"), -1);
    background.ScriptPlayAnimationOnce("missing");
}

BOOST_AUTO_TEST_CASE(AScriptThatWaitsForAnAnimationGoesOnAfterItStartsAgain){
    Background2DAnimation* animation = new Background2DAnimation("again", &background, 0);
    animation->SetLength(1.0f);
    background.AddAnimation(animation);
    ScriptManager& scripts = ScriptManager::getSingleton();
    scripts.RunString(
      "System.Waiter = { go = function(self) background2d:animation_sync('again') waiter_done = 1 end }"
    );
    scripts.AddEntity(ScriptManager::SYSTEM, "Waiter", nullptr);
    const auto done = [&scripts](){return scripts.EvaluateNumber("waiter_done", -1.0f);};
    const auto start = [&scripts](){
        scripts.RunString("waiter_done = 0");
        scripts.ScriptRequest(ScriptManager::SYSTEM, "Waiter", "go", 1);
        scripts.Update(ScriptManager::SYSTEM);
    };
    // Started again while it is waited for: the script waits for the new play.
    background.ScriptPlayAnimationOnce("again");
    start();
    Run(5);
    background.ScriptPlayAnimationOnce("again");
    scripts.Update(ScriptManager::SYSTEM);
    BOOST_CHECK_EQUAL(done(), 0.0f);
    Run(15);
    scripts.Update(ScriptManager::SYSTEM);
    BOOST_CHECK_EQUAL(done(), 1.0f);
    // Started again in a loop, which never ends: the script goes on.
    background.ScriptPlayAnimationOnce("again");
    start();
    background.ScriptPlayAnimationLooped("again");
    scripts.Update(ScriptManager::SYSTEM);
    BOOST_CHECK_EQUAL(done(), 1.0f);
    scripts.RemoveEntity(ScriptManager::SYSTEM, "Waiter");
}

BOOST_AUTO_TEST_CASE(TheBackgroundIsDrawnInTheMainQueueUnlessAMovieIsBehind){
    background.SetImage("system/blank.png");
    background.AddTile(0, 0, 16, 16, 1.0f, 0, 0, 1, 1, VGears::B_ALPHA);
    background.AddTile(16, 0, 16, 16, 1.0f, 0, 0, 1, 1, VGears::B_ADD);
    background.AddTile(32, 0, 16, 16, 1.0f, 0, 0, 1, 1, VGears::B_SUBTRACT);
    bool repeat = false;
    background.renderQueueEnded(Ogre::RENDER_QUEUE_MAIN, "", repeat);
    background.renderQueueEnded(Ogre::RENDER_QUEUE_OVERLAY, "", repeat);
    background.Hide();
    background.Show();
    // With layers that move by themselves or with parallax, the layers are drawn one by one.
    background.AddTile(0, 16, 16, 16, 1.0f, 0, 0, 1, 1, VGears::B_ALPHA, 0, 0, 1);
    background.AddTile(16, 16, 16, 16, 1.0f, 0, 0, 1, 1, VGears::B_ALPHA, 0, 0, 2);
    background.ScriptSetLayerDepth(2, 2048);
    background.ScriptSetLayerScroll(2, 100, 50);
    Run(3);
    background.renderQueueEnded(Ogre::RENDER_QUEUE_MAIN, "", repeat);
}

BOOST_AUTO_TEST_CASE(ManualScrollingMovesTheBackgroundWithTheKeys){
    cv_background2d_manual.SetS("true");
    background.InputDebug(VGears::Event(VGears::ET_KEY_IMPULSE, OIS::KC_W, 0));
    background.InputDebug(VGears::Event(VGears::ET_KEY_IMPULSE, OIS::KC_A, 0));
    background.InputDebug(VGears::Event(VGears::ET_KEY_IMPULSE, OIS::KC_S, 0));
    background.InputDebug(VGears::Event(VGears::ET_KEY_IMPULSE, OIS::KC_D, 0));
    background.InputDebug(VGears::Event(VGears::ET_KEY_IMPULSE, OIS::KC_Q, 0));
    cv_background2d_manual.SetS("false");
    host.camera->Set2DScroll(Ogre::Vector2::ZERO);
}

BOOST_AUTO_TEST_CASE(DebugInformationOfTheBackground){
    cv_debug_background2d.SetS("true");
    background.AddTile(0, 0, 16, 16, 1.0f, 0, 0, 1, 1, VGears::B_ALPHA);
    background.AddAnimation(new Background2DAnimation("dbg", &background, 0));
    background.ScriptPlayAnimationLooped("dbg");
    background.UpdateDebug();
    cv_debug_background2d.SetS("false");
}

BOOST_AUTO_TEST_SUITE_END()
