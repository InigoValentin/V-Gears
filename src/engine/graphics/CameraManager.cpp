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

#include <algorithm>
#include <iostream>
#include <OgreRenderWindow.h>
#include <OgreRoot.h>
#include <OgreViewport.h>
#include <OIS/OIS.h>
#include "engine/graphics/CameraManager.h"
#include "engine/graphics/CameraManagerCommands.h"
#include "engine/ApplicationInterface.h"
#include "engine/config/ConfigVar.h"
#include "engine/input/InputManager.h"
#include "engine/entity/Entity.h"
#include "engine/entity/EntityManager.h"
#include "engine/Timer.h"
#include "common/Logger.h"

namespace{
    /// Near plane of the field and world map cameras.
    const float FIELD_NEAR_CLIP = 0.001f;
    // How far the camera of a movie can be from the one of the field and be the same (units of the field).
    const float FIELD_CAMERA_TOLERANCE = 0.05f;
    /// Near plane of the battle camera.
    const float BATTLE_NEAR_CLIP = 0.05f;
    /// Height of the screen that the projection distance of the battle refers to.
    const float BATTLE_SCREEN_HEIGHT = 240.0f;
}

// Distance of the projection plane of the battle, in pixels of a screen 240 high (set at 0x429ACB in ff7.exe and used
// at 0x42D8A1).
const float CameraManager::DEFAULT_BATTLE_PROJECTION = 512.0f;

ConfigVar cv_cam_speed("camera_speed", "Camera speed", "0.02");

namespace{

    /// Turning speed of the free camera, in radians per second, as the one of the world map.
    const float FREE_CAMERA_TURN_SPEED = 1.5f;

}

/**
 * Camera manager singleton.
 */
template<>CameraManager* Ogre::Singleton<CameraManager>::msSingleton = nullptr;

CameraManager::CameraManager():
  camera_free_(false),
  camera_free_rotate_(false),
  d2_position_(Ogre::Vector3::ZERO),
  d2_orientation_(Ogre::Quaternion::ZERO),
  d2_fov_(0),
  d2_scroll_(Ogre::Vector2::ZERO)
{
    LOG_TRIVIAL("CameraManager started.");
    InitCommands();
    camera_ = Ogre::Root::getSingleton().getSceneManager("Scene")->createCamera("Camera");
    position_initial_
      = Ogre::Vector3(camera_->getPosition().x, camera_->getPosition().y, camera_->getPosition().z);
    orientation_initial_ = Ogre::Quaternion(
      camera_->getOrientation().w, camera_->getOrientation().x,
      camera_->getOrientation().z, camera_->getOrientation().z
    );
    camera_->setNearClipDistance(FIELD_NEAR_CLIP);
    camera_->setFarClipDistance(1000.0f);
    //camera_->setFixedYawAxis(true, Ogre::Vector3::UNIT_Y);
    //camera_->setPosition(Ogre::Vector3(0, 0, 0));
    Ogre::Root::getSingleton().getSceneManager("Scene")->getRootSceneNode()
      ->setPosition(Ogre::Vector3(0, 0, 0));
    //camera_->lookAt(Ogre::Vector3(0, 0, 0));
    Ogre::Root::getSingleton().getSceneManager("Scene")->getRootSceneNode()
      ->lookAt(Ogre::Vector3(0, 0, 0), Ogre::Node::TS_LOCAL);
    Ogre::SceneNode* root = Ogre::Root::getSingleton().getSceneManager("Scene")->getRootSceneNode();
    root_position_initial_ = root->getPosition();
    root_orientation_initial_ = root->getOrientation();
    Ogre::RenderWindow* window = VGears::ApplicationInterface::Get()->getRenderWindow();
    Ogre::SceneManager* bars_scene = Ogre::Root::getSingleton().createSceneManager(
      Ogre::ST_GENERIC, "Bars"
    );
    bars_viewport_ = window->addViewport(bars_scene->createCamera("BarsCamera"), 0);
    bars_viewport_->setBackgroundColour(Ogre::ColourValue(0, 0, 0));
    bars_viewport_->setOverlaysEnabled(false);
    bars_viewport_->setSkiesEnabled(false);
    viewport_ = window->addViewport(camera_, 1);
    viewport_->setBackgroundColour(Ogre::ColourValue(0, 0, 0));
    FitViewport();
}

void CameraManager::FitViewport(){
    Ogre::RenderWindow* window = VGears::ApplicationInterface::Get()->getRenderWindow();
    const float window_width = static_cast<float>(window->getWidth());
    const float window_height = static_cast<float>(window->getHeight());
    if (window_width <= 0.0f || window_height <= 0.0f) return;
    // Relative size of the 4:3 area.
    float width = 1.0f;
    float height = 1.0f;
    if (window_width * 3.0f > window_height * 4.0f) width = (window_height * 4.0f / 3.0f) / window_width;
    else height = (window_width * 3.0f / 4.0f) / window_height;
    viewport_->setDimensions((1.0f - width) / 2.0f, (1.0f - height) / 2.0f, width, height);
    camera_->setAspectRatio(
      Ogre::Real(viewport_->getActualWidth()) / Ogre::Real(viewport_->getActualHeight())
    );
}

CameraManager::~CameraManager(){LOG_TRIVIAL("CameraManager finished.");}

void CameraManager::Input(const VGears::Event& event){}

void CameraManager::Input(const VGears::Event& event, Ogre::Real){
    if (camera_free_ == true){
        Ogre::SceneNode* rootScene =
          Ogre::Root::getSingleton().getSceneManager("Scene") ->getRootSceneNode();

        //else if (event.type == 1)
        if (event.type == VGears::ET_MOUSE_PRESS && event.param1 == OIS::MB_Right)
            camera_free_rotate_ = true;
        //else if (event.type == 5)
        else if (event.type == VGears::ET_MOUSE_RELEASE && event.param1 == OIS::MB_Right)
            camera_free_rotate_ = false;
        //else if (event.type == 8 && camera_free_rotate_ == true){
        else if (event.type == VGears::ET_MOUSE_MOVE && camera_free_rotate_ == true){
            rootScene->rotate(
              Ogre::Vector3::UNIT_Z, Ogre::Radian(Ogre::Degree(-event.param1 * 0.13f))
            );
            rootScene->pitch(Ogre::Degree(-event.param2 * 0.13f));
        }
    }
}

void CameraManager::OnResize(){FitViewport();}

void CameraManager::UpdateDebug(){
    // The free camera moves with Shift and the movement controls, and turns with Shift and L1/R1. It is done here, so it also
    // works while the game is paused.
    InputManager* input = InputManager::getSingletonPtr();
    if (input == nullptr || !input->IsCameraControlActive()) return;
    Ogre::Vector3 movement = Ogre::Vector3::ZERO;
    if (input->IsCameraKeyPressed("walk_left")) movement.x -= 1.0f;
    if (input->IsCameraKeyPressed("walk_right")) movement.x += 1.0f;
    if (input->IsCameraKeyPressed("walk_up")) movement.z -= 1.0f;
    if (input->IsCameraKeyPressed("walk_down")) movement.z += 1.0f;
    const float delta_time = Timer::getSingleton().GetSystemTimeDelta();
    if (!movement.isZeroLength()){
        movement *= cv_cam_speed.GetF() * delta_time;
        // The camera stays where the game puts it and the scene moves the other way, relative to
        // where the camera looks.
        Ogre::Root::getSingleton().getSceneManager("Scene")->getRootSceneNode()->translate(
          -(camera_->getDerivedOrientation() * movement), Ogre::Node::TS_PARENT
        );
    }
    // The same directions and speed as the rotation of the world map.
    float turn = 0;
    if (input->IsCameraKeyPressed("L1")) turn -= 1.0f;
    if (input->IsCameraKeyPressed("R1")) turn += 1.0f;
    if (turn != 0) OrbitFreeCamera(Ogre::Radian(turn * FREE_CAMERA_TURN_SPEED * delta_time));
}

void CameraManager::OrbitFreeCamera(const Ogre::Radian& angle){
    // Around the player, and in battles around the center of the scene. The world map has the Y
    // axis up, the fields and the battles the Z one.
    Ogre::Vector3 pivot = Ogre::Vector3::ZERO;
    Ogre::Vector3 up = Ogre::Vector3::UNIT_Z;
    const EntityManager* entities = EntityManager::getSingletonPtr();
    if (entities != nullptr && !entities->IsBattleModule()){
        if (entities->IsWorldModule()) up = Ogre::Vector3::UNIT_Y;
        const Entity* player = entities->ScriptGetPlayerEntity();
        if (player != nullptr) pivot = player->GetPosition();
    }
    // As the camera does not move, the scene turns the other way.
    Ogre::SceneNode* root = Ogre::Root::getSingleton().getSceneManager("Scene")->getRootSceneNode();
    const Ogre::Vector3 centre = root->_getFullTransform() * pivot;
    const Ogre::Quaternion rotation(-angle, root->getOrientation() * up);
    root->setPosition(centre + rotation * (root->getPosition() - centre));
    root->setOrientation(rotation * root->getOrientation());
}

void CameraManager::ClearField(){}

void CameraManager::ClearBattle(){}

void CameraManager::ClearWorld(){
    // Called when a field is loaded. The free camera stops the 2D scroll from moving the models, so a field with it on
    // shows them apart from the background.
    if (camera_free_) SetCameraFree(false);
}

void CameraManager::SetCameraFree(const bool enable){
    camera_free_ = enable;
    // The world map moves the projection (it sets it in every frame): nothing else does.
    camera_->setFrustumOffset(Ogre::Vector2::ZERO);
    // Undo what the free camera moved and rotated.
    if (!camera_free_){
        Ogre::SceneNode* root
          = Ogre::Root::getSingleton().getSceneManager("Scene")->getRootSceneNode();
        root->setPosition(root_position_initial_);
        root->setOrientation(root_orientation_initial_);
    }
    if (camera_free_ == true){
        camera_->resetFrustumExtents();
        CameraManager::getSingleton().GetCurrentCamera()->setFOVy(
          Ogre::Radian(Ogre::Math::PI / 4.0f)
        );
    }
    else{
        // Set2DScroll sets position and orientation
        Set2DScroll(Get2DScroll());
        // TODO
        //CameraManager::getSingleton().GetCurrentCamera()->setPosition(
        // d2_position_
        //);
        //Ogre::Root::getSingleton().getSceneManager("Scene")
        //  ->getRootSceneNode()->setPosition(d2_position_);
        //CameraManager::getSingleton().GetCurrentCamera()->setOrientation(
        // d2_orientation_
        //);
        //Ogre::Root::getSingleton().getSceneManager("Scene")
        //  ->getRootSceneNode()->setOrientation(d2_orientation_);
        //CameraManager::getSingleton().GetCurrentCamera()->setFOVy(d2_fov_);
        //Set2DScroll(Get2DScroll());
    }
}


void CameraManager::Set2DCamera(
  const Ogre::Vector3 position, const Ogre::Quaternion orientation, const Ogre::Radian fov
){
    d2_position_ = position;
    d2_orientation_ = orientation;
    d2_fov_ = fov;
    // TODO
    CameraManager::getSingleton().GetCurrentCamera()->setPosition(d2_position_);
    //Ogre::Root::getSingleton().getSceneManager("Scene")
    //  ->getRootSceneNode()->setPosition(d2_position_);
    CameraManager::getSingleton().GetCurrentCamera()->setOrientation(d2_orientation_);
    //Ogre::Root::getSingleton().getSceneManager("Scene")
    //  ->getRootSceneNode()->setOrientation(d2_orientation_);
    CameraManager::getSingleton().GetCurrentCamera()->setFOVy(d2_fov_);
    Set2DScroll(Ogre::Vector2::ZERO);
}

void CameraManager::StartBattleCamera(
  const Ogre::Vector3 position, const Ogre::Vector3 orientation
){
    if (module_ != Module::BATTLE){
        LOG_ERROR("Tried to start battle camera but the CameraManager is already in battle mode");
        return;
    }
    /*std::cout << "CAMERA BATTLE START: " << camera_->getPosition().x << ", "
      << camera_->getPosition().y << ", " << camera_->getPosition().z << ", "
      << camera_->getOrientation().w << ", "<< camera_->getOrientation().x << ", "
      << camera_->getOrientation().y << ", " << camera_->getOrientation().z << std::endl;*/
    position_backup_ = Ogre::Vector3(
      camera_->getPosition().x, camera_->getPosition().y, camera_->getPosition().z
    );
    orientation_backup_ = Ogre::Quaternion(
      camera_->getOrientation().w, camera_->getOrientation().x,
      camera_->getOrientation().y, camera_->getOrientation().z
    );
    // The field camera has its own field of view and a frustum moved by the 2D scroll. The battle
    // camera needs the default ones, and a known orientation: lookAt depends on the current
    // orientation, so the camera would look different depending on where the battle started.
    fov_backup_ = camera_->getFOVy();
    // The world map moves the projection to put the player under the middle of the screen. The world map sets it
    // again in every frame, so it is not restored after the battle.
    camera_->setFrustumOffset(Ogre::Vector2::ZERO);
    battle_projection_ = DEFAULT_BATTLE_PROJECTION;
    SetBattleCamera(position, orientation);

    /*Ogre::SceneNode* rootScene =
              Ogre::Root::getSingleton().getSceneManager("Scene") ->getRootSceneNode();
    rootScene->setPosition(position);//, Ogre::Node::TS_LOCAL);
    rootScene->lookAt(orientation, Ogre::Node::TS_WORLD);*/

    /*std::cout << "CAMERA BATTLE START FINISH: " << camera_->getPosition().x << ", "
      << camera_->getPosition().y << ", " << camera_->getPosition().z << ", "
      << camera_->getOrientation().w << ", "<< camera_->getOrientation().x << ", "
      << camera_->getOrientation().y << ", " << camera_->getOrientation().z << std::endl;*/

    /*std::cout << "CAMERA BATTLE START FINISH: " << rootScene->getPosition().x << ", "
      << rootScene->getPosition().y << ", " << rootScene->getPosition().z << ", "
      << rootScene->getOrientation().w << ", "<< rootScene->getOrientation().x << ", "
      << rootScene->getOrientation().y << ", " << rootScene->getOrientation().z << std::endl;*/
}

void CameraManager::SetBattleCamera(const Ogre::Vector3 position, const Ogre::Vector3 orientation){
    // The second vector is the point the camera looks at.
    SetBattleCameraUpright(position, orientation);
}

void CameraManager::SetBattleCameraUpright(
  const Ogre::Vector3 position, const Ogre::Vector3 look_at
){
    Ogre::Vector3 direction = look_at - position;
    if (direction.squaredLength() < 1e-10f) return;
    direction.normalise();
    // Camera axes: X to the right, Y up and Z backwards, with the Z axis of the scene up.
    Ogre::Vector3 right = direction.crossProduct(Ogre::Vector3::UNIT_Z);
    // Looking straight up or down: any side is the right one.
    if (right.squaredLength() < 1e-8f) right = Ogre::Vector3::UNIT_X;
    right.normalise();
    const Ogre::Vector3 up = right.crossProduct(direction);
    camera_->resetFrustumExtents();
    // The battle scenes are big: with a plane this close there is too little depth precision for the far end, and the
    // models lose their far parts (phones show it most).
    camera_->setNearClipDistance(BATTLE_NEAR_CLIP);
    // ff7.exe turns the projection distance into a vertical field of view (0x6614ae): 2 * atan(240 / (2 * H)), about
    // 26 degrees. The view is centred on the whole screen, and the battle UI covers its bottom.
    camera_->setFOVy(Ogre::Radian(2.0f * Ogre::Math::ATan(BATTLE_SCREEN_HEIGHT / (2.0f * battle_projection_))));
    camera_->setPosition(position);
    camera_->setOrientation(Ogre::Quaternion(right, up, -direction));
}

void CameraManager::SetBattleProjection(const float distance){
    battle_projection_ = std::max(1.0f, distance);
    if (module_ != Module::BATTLE) return;
    camera_->setFOVy(Ogre::Radian(2.0f * Ogre::Math::ATan(BATTLE_SCREEN_HEIGHT / (2.0f * battle_projection_))));
}

void CameraManager::EndBattleCamera(){
    /*std::cout << "CAMERA BATTLE END: " << camera_->getPosition().x << ", "
      << camera_->getPosition().y << ", " << camera_->getPosition().z << ", "
      << camera_->getOrientation().w << ", "<< camera_->getOrientation().x << ", "
      << camera_->getOrientation().y << ", " << camera_->getOrientation().z << std::endl;*/
    CameraManager::getSingleton().GetCurrentCamera()->setPosition(
      Ogre::Vector3(position_backup_.x, position_backup_.y, position_backup_.z)
    );
    CameraManager::getSingleton().GetCurrentCamera()->setOrientation(Ogre::Quaternion(
      orientation_backup_.w, orientation_backup_.x, orientation_backup_.y, orientation_backup_.z
    ));
    // Back to the field of view and 2D scroll of the field.
    camera_->setFOVy(fov_backup_);
    camera_->setNearClipDistance(FIELD_NEAR_CLIP);
    Set2DScroll(d2_scroll_);
    /*std::cout << "CAMERA BATTLE END FINISH: " << camera_->getPosition().x << ", "
      << camera_->getPosition().y << ", " << camera_->getPosition().z << ", "
      << camera_->getOrientation().w << ", "<< camera_->getOrientation().x << ", "
      << camera_->getOrientation().y << ", " << camera_->getOrientation().z << std::endl;*/
}

void CameraManager::SetMovieCamera(
  const Ogre::Vector3& position, const Ogre::Quaternion& orientation, const Ogre::Radian& fov,
  const Ogre::Vector2& offset
){
    movie_camera_ = true;
    camera_->setPosition(position);
    camera_->setOrientation(orientation);
    // A movie that shows the view of the field has its focal length from other source in some
    // fields, and the models would not be where the field had them when it starts. If the camera
    // is the one of the field, its field of view is too.
    const bool is_field_camera = d2_position_.distance(position) < FIELD_CAMERA_TOLERANCE
      && d2_orientation_.equals(orientation, Ogre::Radian(0.01f));
    camera_->setFOVy(is_field_camera ? d2_fov_ : fov);
    // The projection of the world map has no offset in the movie.
    camera_->setFrustumOffset(Ogre::Vector2::ZERO);
    // If the camera is the one of the field, the movie shows what the field showed and the scroll
    // of the field is the one that matches it, as the offset of the frame can be empty.
    if (is_field_camera){
        ApplyScroll(d2_scroll_);
        return;
    }
    // The centre of the projection is moved as the scroll of the field was (the movie has the
    // frame the field showed), or the models would jump when the movie starts.
    const float scale = static_cast<float>(viewport_->getActualHeight()) / 240.0f;
    ApplyScroll(Ogre::Vector2(-offset.x * scale, offset.y * scale));
}

void CameraManager::EndMovieCamera(){
    if (!movie_camera_) return;
    movie_camera_ = false;
    camera_->setPosition(d2_position_);
    camera_->setOrientation(d2_orientation_);
    camera_->setFOVy(d2_fov_);
    Set2DScroll(d2_scroll_);
}

void CameraManager::Set2DScroll(const Ogre::Vector2& position){
    d2_scroll_ = position;
    if (movie_camera_) return;
    if(camera_free_ == true) return;
    ApplyScroll(position);
}

void CameraManager::ApplyScroll(const Ogre::Vector2& position){
    float width = static_cast<float>(viewport_->getActualWidth());
    float height = static_cast<float>(viewport_->getActualHeight());
    float left, right, top, bottom;
    camera_->resetFrustumExtents();
    Ogre::RealRect frustrumRect = camera_->getFrustumExtents();
    //camera_->getFrustumExtents(left, right, top, bottom);
    left = frustrumRect.left;
    right = frustrumRect.right;
    top = frustrumRect.top;
    bottom = frustrumRect.bottom;
    float move_x = ((right - left) / width) * position.x;
    float move_y = ((bottom - top) / height) * -position.y;
    camera_->setFrustumExtents(left - move_x, right - move_x, top + move_y, bottom + move_y);
}

const Ogre::Vector2& CameraManager::Get2DScroll() const{return d2_scroll_;}

const Ogre::Vector3 CameraManager::ProjectPointToScreen(const Ogre::Vector3& point){
    Ogre::Vector3 view = camera_->getViewMatrix() * point;
    float z = view.z;
    view = camera_->getProjectionMatrix() * view;
    view.z = z;
    float width = static_cast<float>(viewport_->getActualWidth() / 2);
    float height = static_cast<float>(viewport_->getActualHeight() / 2);
    view.x = width + view.x * width;
    view.y = height - view.y * height;
    return view;
}

std::tuple<float, float, float> CameraManager::ScriptProjectToUi(
  const float x, const float y, const float z
){
    if (camera_ == nullptr || viewport_ == nullptr) return std::make_tuple(0.0f, 0.0f, 0.0f);
    const Ogre::Vector3 point = ProjectPointToScreen(Ogre::Vector3(x, y, z));
    // Pixels to UI units.
    const float scale = 720.0f / static_cast<float>(viewport_->getActualHeight());
    return std::make_tuple(point.x * scale, point.y * scale, point.z);
}

std::tuple<float, float, float, float, float, float, float, float, float> CameraManager::ScriptGetView(){
    if (camera_ == nullptr) return std::make_tuple(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    const Ogre::Vector3 position = camera_->getDerivedPosition();
    const Ogre::Vector3 right = camera_->getDerivedRight();
    const Ogre::Vector3 up = camera_->getDerivedUp();
    return std::make_tuple(
      position.x, position.y, position.z, right.x, right.y, right.z, up.x, up.y, up.z
    );
}

Ogre::Camera* CameraManager::GetCurrentCamera(){return camera_;}

Ogre::Viewport* CameraManager::getViewport(){return viewport_;}

void CameraManager::ScriptSetCamera(
  const int x, const int y, const int z, const int d_x, const int d_y, const int d_z
){
    Ogre::Vector3 position = Ogre::Vector3(x, y, z);
    camera_->setPosition(position);
    //Ogre::Quaternion orientation = position.getRotationTo(Ogre::Vector3(d_x, d_y, d_z));
    //camera_->setOrientation(Ogre::Quaternion(orientation_initial_.w, orientation_initial_.x, orientation_initial_.y, orientation_initial_.z));
    //CameraManager::getSingleton().GetCurrentCamera()->setFixedYawAxis(false);
    //camera_->setOrientation(orientation);
    //camera_->roll(orientation.getRoll());
    //camera_->yaw(orientation.getYaw());
    //camera_->pitch(orientation.getPitch());
    camera_->lookAt(Ogre::Vector3(d_x, d_y, camera_->getPosition().z));
    camera_->lookAt(Ogre::Vector3(d_x, d_y, d_z));
}

void CameraManager::UpdateField(){}

void CameraManager::UpdateBattle(){}

void CameraManager::UpdateWorld(){}
