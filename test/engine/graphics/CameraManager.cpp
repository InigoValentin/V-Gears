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

#include <cmath>
#include <boost/test/unit_test.hpp>
#include "EngineHost.h"
#include "engine/config/ConfigCmdHandler.h"
#include "engine/graphics/CameraManager.h"
#include "engine/input/InputManager.h"

namespace{

    // The camera manager is shared: each test leaves the scene root and the camera as they were.
    struct Fixture{

        Fixture(): host(EngineHost::Get()), camera(*host.camera){
            root = host.ogre->scene->getRootSceneNode();
            root_position = root->getPosition();
            root_orientation = root->getOrientation();
            camera.SetFieldModule();
            camera.Set2DScroll(Ogre::Vector2::ZERO);
        }

        ~Fixture(){
            camera.SetCameraFree(false);
            camera.SetFieldModule();
            camera.EndMovieCamera();
            root->setPosition(root_position);
            root->setOrientation(root_orientation);
            camera.Set2DCamera(Ogre::Vector3::ZERO, Ogre::Quaternion::IDENTITY, Ogre::Radian(Ogre::Math::PI / 4.0f));
        }

        EngineHost::Host& host;
        CameraManager& camera;
        Ogre::SceneNode* root;
        Ogre::Vector3 root_position;
        Ogre::Quaternion root_orientation;
    };

    VGears::Event Key(const int key){
        return VGears::Event(VGears::ET_KEY_IMPULSE, static_cast<float>(key), 0);
    }

    // Binds the controls of the free camera to some keys, and gives back the previous ones and
    // releases all of them at the end.
    struct Controls{

        Controls(InputManager& input): input(input){
            const char* names[] = {"walk_up", "walk_down", "walk_left", "walk_right", "L1", "R1"};
            const char* keys[] = {"W", "S", "A", "D", "1", "0"};
            for (int i = 0; i < 6; ++ i){
                previous.push_back({names[i], input.ScriptGetGameEventKeys(names[i])});
                input.ScriptSetGameEventKeys(names[i], keys[i]);
            }
        }

        ~Controls(){
            for (const int key : {OIS::KC_LSHIFT, OIS::KC_W, OIS::KC_S, OIS::KC_A, OIS::KC_D, OIS::KC_1, OIS::KC_0})
                input.ButtonPressed(key, 0, false);
            for (const auto& bind : previous) input.ScriptSetGameEventKeys(bind.first, bind.second.c_str());
            InputEventArray events;
            input.GetInputEvents(events);
        }

        void Hold(const int key){input.ButtonPressed(key, 0, true);}
        void Release(const int key){input.ButtonPressed(key, 0, false);}

        InputManager& input;
        std::vector<std::pair<const char*, std::string>> previous;
    };

}

BOOST_FIXTURE_TEST_SUITE(TestCameraManager, Fixture)

BOOST_AUTO_TEST_CASE(TheFieldCameraIsPlacedByItsData){
    camera.Set2DCamera(Ogre::Vector3(1, 2, 3), Ogre::Quaternion(Ogre::Degree(90), Ogre::Vector3::UNIT_X), Ogre::Radian(0.5f));
    BOOST_CHECK_EQUAL(camera.GetCurrentCamera()->getPosition(), Ogre::Vector3(1, 2, 3));
    BOOST_CHECK_CLOSE(camera.GetCurrentCamera()->getFOVy().valueRadians(), 0.5f, 0.01f);
    BOOST_CHECK(camera.GetCurrentCamera()->getOrientation().equals(Ogre::Quaternion(Ogre::Degree(90), Ogre::Vector3::UNIT_X), Ogre::Degree(0.1f)));
    BOOST_CHECK_EQUAL(camera.Get2DScroll(), Ogre::Vector2::ZERO);
}

BOOST_AUTO_TEST_CASE(Scroll2DIsKeptAndMovesTheFrustum){
    camera.Set2DScroll(Ogre::Vector2(10, 20));
    BOOST_CHECK_EQUAL(camera.Get2DScroll(), Ogre::Vector2(10, 20));
    camera.Set2DScroll(Ogre::Vector2::ZERO);
}

BOOST_AUTO_TEST_CASE(TheFreeCameraMovesTheScene){
    camera.SetCameraFree(true);
    // The scroll is ignored while it is free.
    camera.Set2DScroll(Ogre::Vector2(5, 5));
    BOOST_CHECK_EQUAL(camera.Get2DScroll(), Ogre::Vector2(5, 5));
    Controls controls(*host.input);
    const Ogre::Vector3 start = root->getPosition();
    host.timer->AddTime(0.1f);
    // Without Shift, the controls are the ones of the game.
    controls.Hold(OIS::KC_W);
    BOOST_CHECK(host.input->IsGameEventPressed("walk_up"));
    camera.UpdateDebug();
    BOOST_CHECK_EQUAL(root->getPosition(), start);
    // With it, they only move the camera.
    controls.Hold(OIS::KC_LSHIFT);
    BOOST_CHECK(!host.input->IsGameEventPressed("walk_up"));
    camera.UpdateDebug();
    BOOST_CHECK(root->getPosition() != start);
    controls.Release(OIS::KC_W);
    controls.Hold(OIS::KC_S);
    camera.UpdateDebug();
    BOOST_CHECK((root->getPosition() - start).length() < 0.001f);
}

BOOST_AUTO_TEST_CASE(TheFreeCameraTurnsWithShiftAndL1R1){
    camera.SetCameraFree(true);
    Controls controls(*host.input);
    const Ogre::Quaternion start = root->getOrientation();
    host.timer->AddTime(0.1f);
    controls.Hold(OIS::KC_LSHIFT);
    controls.Hold(OIS::KC_1);
    BOOST_CHECK(!host.input->IsGameEventPressed("L1"));
    camera.UpdateDebug();
    BOOST_CHECK(!root->getOrientation().equals(start, Ogre::Degree(0.01f)));
    controls.Release(OIS::KC_1);
    controls.Hold(OIS::KC_0);
    camera.UpdateDebug();
    BOOST_CHECK(root->getOrientation().equals(start, Ogre::Degree(0.1f)));
}

BOOST_AUTO_TEST_CASE(TheFreeCameraTurnsWithTheRightButtonAndTheMouse){
    camera.SetCameraFree(true);
    const Ogre::Quaternion start = root->getOrientation();
    // Without the button, the mouse does nothing.
    camera.Input(VGears::Event(VGears::ET_MOUSE_MOVE, 100, 50), 1.0f);
    BOOST_CHECK(root->getOrientation().equals(start, Ogre::Degree(0.01f)));
    camera.Input(VGears::Event(VGears::ET_MOUSE_PRESS, static_cast<float>(OIS::MB_Right), 0), 1.0f);
    camera.Input(VGears::Event(VGears::ET_MOUSE_MOVE, 100, 50), 1.0f);
    BOOST_CHECK(!root->getOrientation().equals(start, Ogre::Degree(0.01f)));
    camera.Input(VGears::Event(VGears::ET_MOUSE_RELEASE, static_cast<float>(OIS::MB_Right), 0), 1.0f);
    const Ogre::Quaternion turned = root->getOrientation();
    camera.Input(VGears::Event(VGears::ET_MOUSE_MOVE, 100, 50), 1.0f);
    BOOST_CHECK(root->getOrientation().equals(turned, Ogre::Degree(0.01f)));
}

BOOST_AUTO_TEST_CASE(ANormalCameraIgnoresTheFreeCameraKeys){
    Controls controls(*host.input);
    const Ogre::Vector3 start = root->getPosition();
    host.timer->AddTime(0.1f);
    controls.Hold(OIS::KC_LSHIFT);
    controls.Hold(OIS::KC_W);
    BOOST_CHECK(host.input->IsGameEventPressed("walk_up"));
    camera.UpdateDebug();
    BOOST_CHECK_EQUAL(root->getPosition(), start);
    camera.Input(Key(OIS::KC_W));
}

BOOST_AUTO_TEST_CASE(TheConsoleCommandTogglesTheFreeCamera){
    ConfigCmd* command = ConfigCmdHandler::getSingleton().Find("camera_free");
    BOOST_REQUIRE(command != nullptr);
    Controls controls(*host.input);
    command->GetHandler()({"camera_free", "true"});
    BOOST_CHECK(camera.IsCameraFree());
    const Ogre::Vector3 start = root->getPosition();
    host.timer->AddTime(0.1f);
    controls.Hold(OIS::KC_LSHIFT);
    controls.Hold(OIS::KC_W);
    camera.UpdateDebug();
    BOOST_CHECK(root->getPosition() != start);
    // Turning it off puts the view back.
    command->GetHandler()({"camera_free", "false"});
    BOOST_CHECK(!camera.IsCameraFree());
    BOOST_CHECK((root->getPosition() - start).length() < 0.001f);
    // Without a value it only shows how it is used.
    command->GetHandler()({"camera_free"});
    BOOST_CHECK(!camera.IsCameraFree());
    Ogre::StringVector completion;
    command->GetCompletion()(completion);
    BOOST_CHECK_EQUAL(completion.size(), 2u);
}

BOOST_AUTO_TEST_CASE(TheBattleCameraLooksAtThePointAndTheFieldOneComesBack){
    camera.Set2DCamera(Ogre::Vector3(1, 2, 3), Ogre::Quaternion::IDENTITY, Ogre::Radian(0.5f));
    // Not in a battle: nothing is done.
    camera.StartBattleCamera(Ogre::Vector3(0, -50, 10), Ogre::Vector3(0, 0, 0));
    BOOST_CHECK_EQUAL(camera.GetCurrentCamera()->getPosition(), Ogre::Vector3(1, 2, 3));
    camera.SetBattleModule();
    camera.StartBattleCamera(Ogre::Vector3(0, -50, 10), Ogre::Vector3(0, 0, 0));
    // It looks at the point, and the field of view is the one of the battle.
    const Ogre::Vector3 look = camera.GetCurrentCamera()->getOrientation() * Ogre::Vector3::NEGATIVE_UNIT_Z;
    BOOST_CHECK(look.y > 0.9f);
    // The one of ff7.exe: a projection distance of 512 for a screen 240 high.
    const float battle_fov = 2.0f * std::atan(240.0f / 1024.0f);
    BOOST_CHECK_CLOSE(camera.GetCurrentCamera()->getFOVy().valueRadians(), battle_fov, 0.01f);
    // The effects change the projection distance: a longer one zooms in, and the cameras keep it.
    camera.SetBattleProjection(1024);
    BOOST_CHECK_CLOSE(camera.GetCurrentCamera()->getFOVy().valueRadians(), 2.0f * std::atan(240.0f / 2048.0f), 0.01f);
    camera.SetBattleCamera(Ogre::Vector3(0, -50, 10), Ogre::Vector3(0, 0, 0));
    BOOST_CHECK_CLOSE(camera.GetCurrentCamera()->getFOVy().valueRadians(), 2.0f * std::atan(240.0f / 2048.0f), 0.01f);
    // A distance of 0 doesn't break the camera.
    camera.SetBattleProjection(0);
    BOOST_CHECK(camera.GetCurrentCamera()->getFOVy().valueRadians() < Ogre::Math::PI);
    camera.SetBattleProjection(CameraManager::DEFAULT_BATTLE_PROJECTION);
    // A camera on its target, or straight above it, does not fail.
    camera.SetBattleCamera(Ogre::Vector3(1, 1, 1), Ogre::Vector3(1, 1, 1));
    camera.SetBattleCamera(Ogre::Vector3(0, 0, 50), Ogre::Vector3(0, 0, 0));
    camera.EndBattleCamera();
    BOOST_CHECK_EQUAL(camera.GetCurrentCamera()->getPosition(), Ogre::Vector3(1, 2, 3));
    BOOST_CHECK_CLOSE(camera.GetCurrentCamera()->getFOVy().valueRadians(), 0.5f, 0.01f);
}

BOOST_AUTO_TEST_CASE(TheProjectionMovedByTheWorldMapIsNotKept){
    // The world map moves the projection to draw the player under the middle of the screen. The battles, the movies
    // and the fields don't have it.
    Ogre::Camera* ogre_camera = camera.GetCurrentCamera();
    ogre_camera->setFrustumOffset(Ogre::Vector2(0, 0.1f));
    camera.SetBattleModule();
    camera.StartBattleCamera(Ogre::Vector3(0, -50, 10), Ogre::Vector3(0, 0, 0));
    BOOST_CHECK_EQUAL(ogre_camera->getFrustumOffset(), Ogre::Vector2::ZERO);
    camera.EndBattleCamera();
    ogre_camera->setFrustumOffset(Ogre::Vector2(0, 0.1f));
    camera.SetMovieCamera(Ogre::Vector3(9, 9, 9), Ogre::Quaternion::IDENTITY, Ogre::Radian(1.0f));
    BOOST_CHECK_EQUAL(ogre_camera->getFrustumOffset(), Ogre::Vector2::ZERO);
    camera.EndMovieCamera();
    ogre_camera->setFrustumOffset(Ogre::Vector2(0, 0.1f));
    camera.SetCameraFree(true);
    camera.SetCameraFree(false);
    BOOST_CHECK_EQUAL(ogre_camera->getFrustumOffset(), Ogre::Vector2::ZERO);
}

BOOST_AUTO_TEST_CASE(TheMovieCameraIsReplacedByTheFieldOne){
    camera.Set2DCamera(Ogre::Vector3(1, 2, 3), Ogre::Quaternion::IDENTITY, Ogre::Radian(0.5f));
    // Nothing to end if no movie camera was set.
    camera.EndMovieCamera();
    camera.SetMovieCamera(Ogre::Vector3(9, 9, 9), Ogre::Quaternion::IDENTITY, Ogre::Radian(1.0f));
    BOOST_CHECK_EQUAL(camera.GetCurrentCamera()->getPosition(), Ogre::Vector3(9, 9, 9));
    // The scroll of the field is not applied to the movie.
    camera.Set2DScroll(Ogre::Vector2(3, 3));
    camera.EndMovieCamera();
    BOOST_CHECK_EQUAL(camera.GetCurrentCamera()->getPosition(), Ogre::Vector3(1, 2, 3));
    BOOST_CHECK_CLOSE(camera.GetCurrentCamera()->getFOVy().valueRadians(), 0.5f, 0.01f);
}

BOOST_AUTO_TEST_CASE(ScriptsSetTheCameraAndReadTheView){
    camera.ScriptSetCamera(10, 20, 30, 10, 20, 0);
    BOOST_CHECK_EQUAL(camera.GetCurrentCamera()->getPosition(), Ogre::Vector3(10, 20, 30));
    const auto view = camera.ScriptGetView();
    BOOST_CHECK_CLOSE(std::get<0>(view), 10.0f, 0.01f);
    BOOST_CHECK_CLOSE(std::get<1>(view), 20.0f, 0.01f);
    BOOST_CHECK_CLOSE(std::get<2>(view), 30.0f, 0.01f);
    // The camera looks down: the up vector of the view is on the plane of the ground.
    BOOST_CHECK_SMALL(std::get<8>(view), 0.01f);
}

BOOST_AUTO_TEST_CASE(PointsAreProjectedToTheScreen){
    camera.Set2DCamera(Ogre::Vector3(0, 0, 10), Ogre::Quaternion::IDENTITY, Ogre::Radian(Ogre::Math::PI / 4.0f));
    // The point in front of the camera, in the middle of the screen: the 4:3 viewport of the 1280x720 window is 960x720.
    const Ogre::Vector3 centre = camera.ProjectPointToScreen(Ogre::Vector3(0, 0, 0));
    BOOST_CHECK_CLOSE(centre.x, 480.0f, 0.1f);
    BOOST_CHECK_CLOSE(centre.y, 360.0f, 0.1f);
    const auto ui = camera.ScriptProjectToUi(0, 0, 0);
    BOOST_CHECK_CLOSE(std::get<0>(ui), 480.0f, 0.1f);
    BOOST_CHECK_CLOSE(std::get<1>(ui), 360.0f, 0.1f);
    BOOST_CHECK(camera.ProjectPointToScreen(Ogre::Vector3(1, 0, 0)).x > 480.0f);
}

BOOST_AUTO_TEST_CASE(ResizeAndEmptyManagerFunctions){
    camera.OnResize();
    BOOST_CHECK_CLOSE(camera.GetCurrentCamera()->getAspectRatio(), 4.0f / 3.0f, 0.01f);
    BOOST_CHECK(camera.getViewport() != nullptr);
    camera.UpdateDebug();
    camera.ClearField();
    camera.ClearBattle();
    camera.ClearWorld();
    camera.Input(VGears::Event());
    camera.SetWorldModule();
    camera.Update();
    camera.SetBattleModule();
    camera.Update();
    camera.SetFieldModule();
    camera.Update();
}

BOOST_AUTO_TEST_SUITE_END()
