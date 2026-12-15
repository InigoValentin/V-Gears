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

#include <algorithm>
#include <cmath>
#include <OgreEntity.h>
#include <OgreMaterialManager.h>
#include <OgreRoot.h>
#include <OgreSceneManager.h>
#include "common/Logger.h"
#include "engine/graphics/CameraManager.h"
#include "modules/minigame/ChocoboModule.h"

template<> VGears::ChocoboModule* Ogre::Singleton<VGears::ChocoboModule>::msSingleton = nullptr;

namespace VGears{

    namespace{

        const char* const RESOURCE_GROUP = "MINIGAME_MODELS";
        const char* const COLOUR_MATERIAL = "chocobo/colour";
        const char* const TRACK_NAMES[2] = {"long", "short"};
        /** The camera while the race is only shown: guides per second, height over the track, and how far ahead. */
        const float GUIDES_PER_SECOND = 20.0f;
        const float CAMERA_HEIGHT = 3000.0f;
        const float LOOK_AHEAD = 25.0f;
        const float NEAR_CLIP = 16.0f;
        const float FAR_CLIP = 120000.0f;
    }

    ChocoboModule::~ChocoboModule(){
        // The scene may be gone already, so nothing of it is touched.
        if (running_) Ogre::Root::getSingleton().removeFrameListener(this);
    }

    void ChocoboModule::Clear(){
        Stop();
        for (auto& track : guides_) track.clear();
    }

    void ChocoboModule::AddGuide(const int track, const std::array<int, 3>& left, const std::array<int, 3>& right){
        if (track < 0 || track > 1) return;
        guides_[track].push_back({left, right});
    }

    Ogre::Vector3 ChocoboModule::ToEngine(const std::array<int, 3>& point){
        // The engine has y up and z to the viewer; the PlayStation, y down and z away from it.
        return Ogre::Vector3(static_cast<float>(point[0]), -static_cast<float>(point[1]), -static_cast<float>(point[2]));
    }

    bool ChocoboModule::Start(const int track){
        Stop();
        if (track < 0 || track > 1 || guides_[track].size() < 2) return false;
        const std::string name = std::string("chocobo_") + TRACK_NAMES[track];
        Ogre::ResourceGroupManager& groups = Ogre::ResourceGroupManager::getSingleton();
        if (!groups.resourceExists(RESOURCE_GROUP, name + ".mesh")) return false;
        // The polygons have the colours of their vertices.
        Ogre::MaterialPtr material = Ogre::MaterialManager::getSingleton().getByName(COLOUR_MATERIAL, RESOURCE_GROUP);
        if (material){
            for (unsigned short t = 0; t < material->getNumTechniques(); ++ t){
                Ogre::Technique* technique = material->getTechnique(t);
                for (unsigned short p = 0; p < technique->getNumPasses(); ++ p)
                    technique->getPass(p)->setVertexColourTracking(Ogre::TVC_AMBIENT | Ogre::TVC_DIFFUSE);
            }
        }
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        try{
            root_ = scene->getRootSceneNode()->createChildSceneNode("Chocobo");
            root_->attachObject(scene->createEntity("ChocoboTrack", name + ".mesh", RESOURCE_GROUP));
            if (groups.resourceExists(RESOURCE_GROUP, name + "_sky.mesh")){
                sky_node_ = root_->createChildSceneNode("ChocoboSky");
                sky_node_->attachObject(scene->createEntity("ChocoboSky", name + "_sky.mesh", RESOURCE_GROUP));
            }
        }
        catch (const Ogre::Exception& exception){
            LOG_ERROR("Could not create the chocobo track: " + exception.getDescription());
            Stop();
            return false;
        }
        track_ = track;
        position_ = 0;
        running_ = true;
        Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        camera_position_ = camera->getPosition();
        camera_orientation_ = camera->getOrientation();
        camera_fov_ = camera->getFOVy();
        camera->resetFrustumExtents();
        far_clip_ = camera->getFarClipDistance();
        camera->setFarClipDistance(FAR_CLIP);
        near_clip_ = camera->getNearClipDistance();
        camera->setNearClipDistance(NEAR_CLIP);
        Ogre::Root::getSingleton().addFrameListener(this);
        UpdateCamera();
        return true;
    }

    void ChocoboModule::Stop(){
        if (root_ != nullptr){
            Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
            for (const char* entity : {"ChocoboTrack", "ChocoboSky"})
                if (scene->hasEntity(entity)) scene->destroyEntity(entity);
            root_->removeAndDestroyAllChildren();
            scene->destroySceneNode(root_);
            root_ = nullptr;
            sky_node_ = nullptr;
        }
        if (!running_) return;
        running_ = false;
        Ogre::Root::getSingleton().removeFrameListener(this);
        Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        camera->setPosition(camera_position_);
        camera->setOrientation(camera_orientation_);
        camera->setFOVy(camera_fov_);
        camera->setFarClipDistance(far_clip_);
        camera->setNearClipDistance(near_clip_);
    }

    void ChocoboModule::UpdateCamera(){
        const auto& guides = guides_[track_];
        const int count = static_cast<int>(guides.size());
        const auto middle = [&](const float place){
            const int first = static_cast<int>(std::floor(place));
            const float fraction = place - first;
            const auto& a = guides[((first % count) + count) % count];
            const auto& b = guides[(((first + 1) % count) + count) % count];
            const Ogre::Vector3 from = (ToEngine(a[0]) + ToEngine(a[1])) * 0.5f;
            const Ogre::Vector3 to = (ToEngine(b[0]) + ToEngine(b[1])) * 0.5f;
            return from + (to - from) * fraction;
        };
        const Ogre::Vector3 here = middle(position_);
        const Ogre::Vector3 ahead = middle(position_ + LOOK_AHEAD);
        const Ogre::Vector3 eye = here + Ogre::Vector3(0, CAMERA_HEIGHT, 0);
        Ogre::Vector3 direction = ahead - eye;
        direction.normalise();
        Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        camera->setPosition(eye);
        Ogre::Vector3 right = direction.crossProduct(Ogre::Vector3::UNIT_Y);
        right.normalise();
        camera->setOrientation(Ogre::Quaternion(right, right.crossProduct(direction), -direction));
        // The sky goes with the camera.
        if (sky_node_ != nullptr) sky_node_->setPosition(eye);
    }

    bool ChocoboModule::frameStarted(const Ogre::FrameEvent& event){
        if (!running_) return true;
        position_ += std::min(event.timeSinceLastFrame, 0.1f) * GUIDES_PER_SECOND;
        UpdateCamera();
        return true;
    }
}
