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
#include <cstring>
#include <map>
#include <OgreBillboardSet.h>
#include <OgreBillboard.h>
#include <OgreEntity.h>
#include <OgreMaterialManager.h>
#include <OgreMeshManager.h>
#include <random>
#include <OgreRenderSystem.h>
#include <OgreRenderWindow.h>
#include <OgreViewport.h>
#include <OgreRoot.h>
#include <OgreSceneManager.h>
#include "common/Logger.h"
#include "engine/ApplicationInterface.h"
#include "engine/graphics/CameraManager.h"
#include "engine/input/InputManager.h"
#include "engine/Timer.h"
#include "modules/minigame/ChocoboModule.h"

template<> VGears::ChocoboModule* Ogre::Singleton<VGears::ChocoboModule>::msSingleton = nullptr;

namespace VGears{

    namespace{

        const char* const RESOURCE_GROUP = "MINIGAME_MODELS";
        /** About how light the grey of the chocobo is, from 0 to 1. */
        const float GREY = 0.75f;
        const char* const COLOUR_MATERIAL = "chocobo/colour";
        const char* const TRACK_NAMES[2] = {"long", "short"};
        /** The camera while the race is only shown: guides per second, height over the track, and how far ahead. */
        const float GUIDES_PER_SECOND = 20.0f;
        const float CAMERA_HEIGHT = 3000.0f;
        const float LOOK_AHEAD = 25.0f;
        /** The models of the race are small compared to the track. */
        const float PREVIEW_SCALE = 10.0f;
        const float NEAR_CLIP = 16.0f;
        const float FAR_CLIP = 120000.0f;
        /** Where the model of the picture of the screen of the bets is, high over the track. */
        const float VIEW_HEIGHT = 60000.0f;
    }

    ChocoboModule::~ChocoboModule(){
        // The scene may be gone already, so nothing of it is touched.
        if (running_) Ogre::Root::getSingleton().removeFrameListener(this);
    }

    void ChocoboModule::Clear(){
        Stop();
        for (auto& track : guides_) track.clear();
        for (auto& track : scenery_) track.clear();
    }

    void ChocoboModule::AddScenery(
      const int track, const std::array<int, 3>& position, const int width, const int height, const std::string& image
    ){
        if (track < 0 || track > 1) return;
        // The sizes of the file are quarters of the world units: the code of the game multiplies the height by 4 (0x7665e4),
        // and the images are square, so the objects are as wide as they are tall (the width that the code of the game
        // gives them was not found to be four times the one of the file).
        // ff7.exe (0x7665e4) draws an object between its position and a point four times its height lower (up, if the size is
        // negative), and picks the other texture coordinates for exactly the negative ones (0x766835), so the image is the
        // same way up for both. The positions of the file agree: the negative ones are on the floor and the others are
        // four times their height above it.
        scenery_[track].push_back({position, std::abs(width) * 4, std::abs(height) * 4, image, width < 0 || height < 0});
    }

    void ChocoboModule::AddGuide(const int track, const ChocoboRace::Guide& guide){
        if (track < 0 || track > 1) return;
        guides_[track].push_back(guide);
    }

    void ChocoboModule::SetSprintGuide(const int track, const int guide){
        if (track >= 0 && track <= 1) sprint_[track] = guide;
    }

    Ogre::Vector3 ChocoboModule::ToEngine(const std::array<int, 3>& point){
        // The file has y up (the camera of the race adds its height to the ground) and z away from the viewer; the engine has
        // z to the viewer.
        return Ogre::Vector3(static_cast<float>(point[0]), static_cast<float>(point[1]), -static_cast<float>(point[2]));
    }

    int ChocoboModule::GetPlayerDepth() const{
        if (!race_) return 0;
        const Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        const Ogre::Vector3 offset = ToEngine(race_->GetRacer(0).position) - camera->getPosition();
        return static_cast<int>(std::max(0.0f, offset.dotProduct(camera->getRealDirection())));
    }

    bool ChocoboModule::Start(const int track){
        return Show(track);
    }

    bool ChocoboModule::StartRace(
      const int track, const ChocoboRace::PlayerStats& player, const int race_class, const int seed,
      const RacerModels& models, const bool spectator
    ){
        if (!Show(track)) return false;
        ChocoboRace::Config config;
        config.guides = guides_[track];
        config.classes = classes_;
        config.sprint_guide = sprint_[track];
        config.race_class = race_class;
        // Without a seed the race is different each time.
        models_ = models;
        spectator_ = spectator;
        animated_ = {};
        race_.reset(new ChocoboRace(config, seed != 0 ? static_cast<uint32_t>(seed) : std::random_device()()));
        if (!spectator) race_->SetPlayer(player);
        race_time_ = 0;
        clock_ = 0;
        frozen_ = false;
        camera_forward_ = Ogre::Vector3::ZERO;
        chase_started_ = false;
        finish_ticks_ = 0.0f;
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        Ogre::ResourceGroupManager& groups = Ogre::ResourceGroupManager::getSingleton();
        // The racers are boxes if their models are not converted.
        for (int i = 0; i < ChocoboRace::RACERS; ++ i){
            const std::string name = "ChocoboRacer" + std::to_string(i);
            Ogre::MaterialPtr material = Ogre::MaterialManager::getSingleton().getByName(name, RESOURCE_GROUP);
            if (!material){
                material = Ogre::MaterialManager::getSingleton().create(name, RESOURCE_GROUP);
                Ogre::Pass* pass = material->getTechnique(0)->getPass(0);
                const Ogre::ColourValue colour = i == 0 ?
                  Ogre::ColourValue(1, 1, 0) : Ogre::ColourValue(0.2f + 0.15f * i, 0.4f, 1.0f - 0.15f * i);
                // Lit, with only the light that the material gives itself, because without lighting the colours
                // are the ones of the vertices.
                pass->setLightingEnabled(true);
                pass->setDiffuse(Ogre::ColourValue::Black);
                pass->setAmbient(Ogre::ColourValue::Black);
                pass->setSelfIllumination(colour);
            }
            racer_nodes_[i] = root_->createChildSceneNode(name);
            const std::string chocobo = "chocobo_" + models.chocobo + ".mesh";
            const std::string rider_name = i == 0 && !spectator ? models.player_rider : models.opponent_rider;
            const std::string rider = "chocobo_" + rider_name + ".mesh";
            if (!models.chocobo.empty() && groups.resourceExists(RESOURCE_GROUP, chocobo)){
                // The models are drawn in the units of the PlayStation, which are small: the node scales them.
                Ogre::SceneNode* model_node = racer_nodes_[i]->createChildSceneNode(name + "Model");
                model_node->setScale(models.scale, models.scale, models.scale);
                // The models of the file look at +z of the engine: the heading turns the whole node.
                // The colour of the chocobo: the one of its place, or the one of the player, and the shade of its type.
                const ChocoboRace::Racer& racer = race_->GetRacer(i);
                std::array<float, 3> tint = models.racer_tints[i];
                if (i == 0 && !spectator && racer.body >= 0 && racer.body < static_cast<int>(models.player_tints.size()))
                    tint = models.player_tints[racer.body];
                const std::array<float, 3>& shade = models.tints[std::min(std::max(racer.colour, 0), 3)];
                for (int c = 0; c < 3; ++ c) tint[c] += shade[c];
                Ogre::Entity* entity = scene->createEntity(name + "Chocobo", chocobo, RESOURCE_GROUP);
                Tint(entity, tint);
                model_node->attachObject(entity);
                animated_[i][0] = {entity, 0, -1};
                if (!rider_name.empty() && groups.resourceExists(RESOURCE_GROUP, rider)){
                    Ogre::SceneNode* rider_node = model_node->createChildSceneNode(name + "Rider");
                    rider_node->setPosition(models.rider_offset);
                    Ogre::Entity* rider_entity = scene->createEntity(name + "RiderEntity", rider, RESOURCE_GROUP);
                    rider_node->attachObject(rider_entity);
                    animated_[i][1] = {rider_entity, i == 0 && !spectator ? 1 : 2, -1};
                }
                continue;
            }
            Ogre::Entity* box = scene->createEntity(name, Ogre::SceneManager::PT_CUBE);
            box->setMaterial(material);
            racer_nodes_[i]->attachObject(box);
            racer_nodes_[i]->setScale(6.0f, 8.0f, 12.0f);
        }
        UpdateRace();
        return true;
    }

    void ChocoboModule::Tint(Ogre::Entity* entity, const std::array<float, 3>& tint){
        // The chocobo is drawn in greys and the game adds the tint to them: what is added is made light of the
        // material and what is taken away makes the grey darker.
        const auto percent = [](const float value){return static_cast<int>(std::lround(value * 100.0f));};
        const std::string key = "/tint" + std::to_string(percent(tint[0])) + "_" + std::to_string(percent(tint[1])) + "_" +
          std::to_string(percent(tint[2]));
        for (unsigned int i = 0; i < entity->getNumSubEntities(); ++ i){
            Ogre::SubEntity* part = entity->getSubEntity(i);
            const std::string name = part->getMaterialName() + key;
            Ogre::MaterialPtr material = Ogre::MaterialManager::getSingleton().getByName(name, RESOURCE_GROUP);
            if (!material){
                material = part->getMaterial()->clone(name);
                Ogre::ColourValue light(0, 0, 0);
                Ogre::ColourValue grey(1, 1, 1);
                for (int c = 0; c < 3; ++ c){
                    light[c] = std::max(tint[c], 0.0f);
                    grey[c] = std::max(1.0f + std::min(tint[c], 0.0f) / GREY, 0.0f);
                }
                for (unsigned short t = 0; t < material->getNumTechniques(); ++ t){
                    for (unsigned short p = 0; p < material->getTechnique(t)->getNumPasses(); ++ p){
                        Ogre::Pass* pass = material->getTechnique(t)->getPass(p);
                        pass->setSelfIllumination(light);
                        pass->setDiffuse(grey);
                        pass->setAmbient(grey);
                    }
                }
            }
            part->setMaterial(material);
        }
    }

    bool ChocoboModule::GetTopTwo(int& first, int& second) const{
        if (!race_) return false;
        first = second = -1;
        for (int i = 0; i < ChocoboRace::RACERS; ++ i){
            if (race_->Place(i) == 1) first = i;
            else if (race_->Place(i) == 2) second = i;
        }
        return first >= 0 && second >= 0;
    }

    bool ChocoboModule::Preview(const std::vector<std::string>& names, const std::string& animation){
        Stop();
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        root_ = scene->getRootSceneNode()->createChildSceneNode("Chocobo");
        preview_animations_.clear();
        const int columns = 8;
        for (size_t i = 0; i < names.size(); ++ i){
            try{
                Ogre::Entity* entity = scene->createEntity(
                  "ChocoboRacer" + std::to_string(i), "chocobo_" + names[i] + ".mesh", RESOURCE_GROUP
                );
                Ogre::SceneNode* node = root_->createChildSceneNode("ChocoboRacer" + std::to_string(i));
                node->attachObject(entity);
                node->setScale(PREVIEW_SCALE, PREVIEW_SCALE, PREVIEW_SCALE);
                node->setPosition(
                  static_cast<float>(i % columns) * 700.0f - 2400.0f, -static_cast<float>(i / columns) * 700.0f, 0
                );
                if (!animation.empty() && entity->hasSkeleton() && entity->getSkeleton()->hasAnimation(animation)){
                    Ogre::AnimationState* state = entity->getAnimationState(animation);
                    state->setEnabled(true);
                    state->setLoop(true);
                    preview_animations_.push_back(state);
                }
            }
            catch (const Ogre::Exception& exception){
                LOG_ERROR("Could not show the chocobo model " + names[i] + ": " + exception.getDescription());
            }
        }
        Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        camera_position_ = camera->getPosition();
        camera_orientation_ = camera->getOrientation();
        camera_fov_ = camera->getFOVy();
        camera->resetFrustumExtents();
        if (camera_fov_race_ > 0) camera->setFOVy(Ogre::Radian(Ogre::Degree(camera_fov_race_)));
        far_clip_ = camera->getFarClipDistance();
        near_clip_ = camera->getNearClipDistance();
        camera->setFarClipDistance(FAR_CLIP);
        camera->setNearClipDistance(NEAR_CLIP);
        camera->setPosition(Ogre::Vector3(0, -1200, 6000));
        camera->setOrientation(Ogre::Quaternion::IDENTITY);
        preview_ = true;
        running_ = true;
        Ogre::Root::getSingleton().addFrameListener(this);
        return true;
    }

    bool ChocoboModule::Show(const int track){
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
                Ogre::Entity* sky = scene->createEntity("ChocoboSky", name + "_sky.mesh", RESOURCE_GROUP);
                // The sky is drawn first and doesn't hide anything: the camera is inside of it.
                sky->setRenderQueueGroup(Ogre::RENDER_QUEUE_BACKGROUND);
                if (material){
                    const std::string sky_material = std::string(COLOUR_MATERIAL) + "/sky";
                    Ogre::MaterialManager& materials = Ogre::MaterialManager::getSingleton();
                    if (!materials.resourceExists(sky_material, RESOURCE_GROUP)){
                        Ogre::MaterialPtr copy = material->clone(sky_material);
                        Ogre::Pass* pass = copy->getTechnique(0)->getPass(0);
                        pass->setDepthWriteEnabled(false);
                        pass->setDepthCheckEnabled(false);
                    }
                    sky->setMaterialName(sky_material, RESOURCE_GROUP);
                }
                sky_node_->attachObject(sky);
            }
        }
        catch (const Ogre::Exception& exception){
            LOG_ERROR("Could not create the chocobo track: " + exception.getDescription());
            Stop();
            return false;
        }
        ShowScenery(track);
        track_ = track;
        position_ = 0;
        running_ = true;
        Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        camera_position_ = camera->getPosition();
        camera_orientation_ = camera->getOrientation();
        camera_fov_ = camera->getFOVy();
        camera->resetFrustumExtents();
        if (camera_fov_race_ > 0) camera->setFOVy(Ogre::Radian(Ogre::Degree(camera_fov_race_)));
        far_clip_ = camera->getFarClipDistance();
        camera->setFarClipDistance(FAR_CLIP);
        near_clip_ = camera->getNearClipDistance();
        camera->setNearClipDistance(NEAR_CLIP);
        Ogre::Root::getSingleton().addFrameListener(this);
        UpdateCamera();
        return true;
    }

    void ChocoboModule::ShowScenery(const int track){
        // One set of billboards for each image: the objects face the camera.
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        std::map<std::string, Ogre::BillboardSet*> sets;
        for (const Scenery& object : scenery_[track]){
            const std::string material = std::string("chocobo/scenery/") + object.image;
            if (!Ogre::MaterialManager::getSingleton().resourceExists(material, RESOURCE_GROUP)) continue;
            Ogre::BillboardSet*& set = sets[object.image + (object.turned ? "#" : "")];
            if (set == nullptr){
                const std::string name = "ChocoboScenery" + std::to_string(billboard_sets_.size());
                try{
                    set = scene->createBillboardSet(name, 64);
                    set->setMaterialName(material, RESOURCE_GROUP);
                    set->setDefaultDimensions(object.width, object.height);
                    set->setAutoextend(true);
                    // The position of an object is its top, or its bottom if the size is negative, and not its center.
                    set->setBillboardOrigin(object.turned ? Ogre::BBO_BOTTOM_CENTER : Ogre::BBO_TOP_CENTER);
                    root_->attachObject(set);
                    billboard_sets_.push_back(name);
                }
                catch (const Ogre::Exception& exception){
                    LOG_ERROR("Could not create the chocobo scenery " + object.image + ": " + exception.getDescription());
                    set = nullptr;
                    continue;
                }
            }
            Ogre::Billboard* billboard = set->createBillboard(ToEngine(object.position));
            billboard->setDimensions(static_cast<float>(object.width), static_cast<float>(object.height));
        }
    }

    void ChocoboModule::HideRacer(){
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        if (view_viewport_ != nullptr){
            VGears::ApplicationInterface::Get()->getRenderWindow()->removeViewport(view_viewport_->getZOrder());
            view_viewport_ = nullptr;
        }
        if (view_camera_ != nullptr){
            scene->destroyCamera(view_camera_);
            view_camera_ = nullptr;
        }
        if (view_node_ != nullptr){
            view_node_->detachAllObjects();
            scene->destroySceneNode(view_node_);
            view_node_ = nullptr;
        }
        if (view_entity_ != nullptr){
            scene->destroyEntity(view_entity_);
            view_entity_ = nullptr;
        }
        view_animation_ = nullptr;
    }

    void ChocoboModule::ShowRacer(const int racer, const float left, const float top, const float width, const float height){
        HideRacer();
        if (racer < 0 || racer >= ChocoboRace::RACERS || !running_) return;
        Ogre::Entity* source = animated_[racer][0].entity;
        if (source == nullptr) return;
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        view_entity_ = source->clone("ChocoboView");
        // Far from the track, where the camera of the race does not see it.
        view_node_ = scene->getRootSceneNode()->createChildSceneNode("ChocoboView", Ogre::Vector3(0, VIEW_HEIGHT, 0));
        view_node_->setScale(models_.scale, models_.scale, models_.scale);
        view_node_->attachObject(view_entity_);
        if (view_entity_->hasSkeleton() && !models_.animations[0].empty()
          && view_entity_->getSkeleton()->hasAnimation(models_.animations[0][0])){
            view_animation_ = view_entity_->getAnimationState(models_.animations[0][0]);
            view_animation_->setEnabled(true);
            view_animation_->setLoop(true);
        }
        // The camera looks at the middle of the model from the side, as far as it takes to fit in.
        const Ogre::AxisAlignedBox box = view_entity_->getBoundingBox();
        float radius = box.getHalfSize().length() * models_.scale;
        Ogre::Vector3 centre = view_node_->getPosition() + box.getCenter() * models_.scale;
        // The box is bigger than the model in its poses, and the model is in its upper half.
        centre.y += radius * 0.5f;
        radius *= 0.65f;
        view_camera_ = scene->createCamera("ChocoboViewCamera");
        const Ogre::Radian fov = Ogre::Degree(30);
        view_camera_->setFOVy(fov);
        view_camera_->setNearClipDistance(NEAR_CLIP);
        view_camera_->setFarClipDistance(FAR_CLIP);
        const float distance = radius / std::sin(fov.valueRadians() / 2.0f);
        Ogre::Vector3 direction(1.0f, 0.1f, 0.3f);
        direction.normalise();
        view_camera_->setPosition(centre + direction * distance);
        view_camera_->lookAt(centre);
        // The part of the screen is a part of the 4:3 area of the game.
        Ogre::Viewport* game = CameraManager::getSingleton().getViewport();
        const float x = game->getLeft() + left * game->getWidth();
        const float y = game->getTop() + top * game->getHeight();
        view_viewport_ = VGears::ApplicationInterface::Get()->getRenderWindow()->addViewport(
          view_camera_, 5, x, y, width * game->getWidth(), height * game->getHeight()
        );
        view_viewport_->setClearEveryFrame(true, Ogre::FBT_DEPTH);
        view_viewport_->setOverlaysEnabled(false);
        view_viewport_->setSkiesEnabled(false);
        view_camera_->setAspectRatio(
          Ogre::Real(view_viewport_->getActualWidth()) / Ogre::Real(view_viewport_->getActualHeight())
        );
    }

    void ChocoboModule::Stop(){
        HideRacer();
        if (root_ != nullptr){
            Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
            for (const std::string& name : billboard_sets_)
                if (scene->hasBillboardSet(name)) scene->destroyBillboardSet(name);
            billboard_sets_.clear();
            for (const char* entity : {"ChocoboTrack", "ChocoboSky"})
                if (scene->hasEntity(entity)) scene->destroyEntity(entity);
            // The preview can have many more entities than a race.
            for (int i = 0; i < 64; ++ i){
                const std::string name = "ChocoboRacer" + std::to_string(i);
                for (const char* suffix : {"", "Chocobo", "RiderEntity"})
                    if (scene->hasEntity(name + suffix)) scene->destroyEntity(name + suffix);
                if (i < ChocoboRace::RACERS) racer_nodes_[i] = nullptr;
            }
            root_->removeAndDestroyAllChildren();
            scene->destroySceneNode(root_);
            root_ = nullptr;
            sky_node_ = nullptr;
        }
        race_.reset();
        preview_ = false;
        preview_animations_.clear();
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
            const Ogre::Vector3 from = (ToEngine(a.left) + ToEngine(a.right)) * 0.5f;
            const Ogre::Vector3 to = (ToEngine(b.left) + ToEngine(b.right)) * 0.5f;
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

    void ChocoboModule::Animate(const int index, const float seconds){
        const ChocoboRace::Racer& racer = race_->GetRacer(index);
        // The animations of the file are run, turbo, win, draw, lose and tired.
        int wanted = 0;
        if (racer.finished) wanted = racer.place == 1 ? 2 : (racer.place <= 3 ? 3 : 4);
        else if (racer.tired) wanted = 5;
        else if (racer.turbo_timer > 0) wanted = 1;
        for (Animated& animated : animated_[index]){
            if (animated.entity == nullptr || !animated.entity->hasSkeleton()) continue;
            const auto& names = models_.animations[animated.model];
            // A model with less animations plays the last that it has.
            if (names.empty()) continue;
            const int number = std::min<int>(wanted, static_cast<int>(names.size()) - 1);
            Ogre::Skeleton* skeleton = animated.entity->getSkeleton();
            if (animated.playing != number){
                if (animated.playing >= 0){
                    const std::string& old = names[std::min<int>(animated.playing, static_cast<int>(names.size()) - 1)];
                    if (skeleton->hasAnimation(old)) animated.entity->getAnimationState(old)->setEnabled(false);
                }
                animated.playing = number;
                if (skeleton->hasAnimation(names[number])){
                    Ogre::AnimationState* state = animated.entity->getAnimationState(names[number]);
                    state->setEnabled(true);
                    state->setLoop(!racer.finished);
                    state->setTimePosition(0);
                }
            }
            if (skeleton->hasAnimation(names[number])) animated.entity->getAnimationState(names[number])->addTime(seconds);
        }
    }

    void ChocoboModule::UpdateRace(){
        if (!race_) return;
        for (int i = 0; i < ChocoboRace::RACERS; ++ i){
            const ChocoboRace::Racer& racer = race_->GetRacer(i);
            const Ogre::Vector3 position = ToEngine(racer.position);
            racer_nodes_[i]->setPosition(position + Ogre::Vector3(0, 40, 0));
            const Ogre::Vector3 forward = HeadingToEngine(racer.heading);
            racer_nodes_[i]->setOrientation(Ogre::Vector3::UNIT_Z.getRotationTo(forward));
            Animate(i, frame_seconds_);
        }
        // The camera follows the player, or the leader if the player only watches.
        int followed = 0;
        if (spectator_){
            const std::array<int, ChocoboRace::RACERS> ranks = race_->Ranks();
            for (int i = 0; i < ChocoboRace::RACERS; ++ i) if (ranks[i] == 1) followed = i;
        }
        const ChocoboRace::Racer& player = race_->GetRacer(followed);
        // The camera looks along the track, not where the chocobo faces: when the chocobo changes lane it moves
        // sideways in the view instead of turning it. The direction of the track is smoothed over the guides ahead.
        Ogre::Vector3 forward = HeadingToEngine(player.heading);
        const int guides = race_->GuideCount();
        if (guides > 8){
            const Ogre::Vector3 from = ToEngine(race_->TrackPoint(player.guide, 128));
            const Ogre::Vector3 to = ToEngine(race_->TrackPoint((player.guide + 6) % guides, 128));
            Ogre::Vector3 along(to.x - from.x, 0, to.z - from.z);
            if (along.squaredLength() > 1.0f){
                along.normalise();
                if (camera_forward_ == Ogre::Vector3::ZERO) camera_forward_ = along;
                else{
                    const float blend = 1.0f - std::exp(-5.0f * std::max(frame_seconds_, 0.001f));
                    camera_forward_ = camera_forward_ + (along - camera_forward_) * blend;
                    camera_forward_.normalise();
                }
                forward = camera_forward_;
            }
        }
        // The chase camera of ff7.exe (0x767a60, the default mode, and 0x768269): at 30 updates per second the eye goes
        // towards a point behind the racer (4096 >> shift units, over the ground by "height") and the point that the
        // camera looks at towards the racer ("look" over it), each in two smoothing steps. The weights are the ones of
        // the code: the eye and the point at the first step half and half for the horizontal and seven eighths for the
        // heights, and at the second step three quarters and seven eighths.
        const Ogre::Vector3 target = ToEngine(player.position);
        const float distance = static_cast<float>(4096 >> std::max(0, chase_shift_));
        const float seconds = std::max(frame_seconds_, 0.001f);
        const float ticks = seconds * 30.0f;
        const auto keep = [&](const float weight){return std::pow(weight, ticks);};
        const bool finished = !spectator_ && race_->PlayerFinished();
        if (finished && chase_started_){
            // When the player has finished, ff7.exe (0x768000) puts the camera over the chocobo (800 units up, looking at 200
            // over its feet) and takes it around it at 683 units (4096 / 6), 16 4096ths of a turn each update. The first
            // smoothing step is skipped.
            finish_ticks_ += ticks;
            const float angle = finish_ticks_ * 16.0f * 2.0f * 3.14159265f / 4096.0f;
            const float radius = 4096.0f / 6.0f;
            const Ogre::Vector3 eye_target(target.x - std::sin(angle) * radius, target.y + 800.0f, target.z + std::cos(angle) * radius);
            const Ogre::Vector3 look_target(target.x, target.y + 200.0f, target.z);
            const float around = keep(0.75f);
            const float up = keep(0.875f);
            chase_eye_.x = chase_eye_.x * around + eye_target.x * (1.0f - around);
            chase_eye_.z = chase_eye_.z * around + eye_target.z * (1.0f - around);
            chase_eye_.y = chase_eye_.y * up + eye_target.y * (1.0f - up);
            chase_look_at_.x = chase_look_at_.x * around + look_target.x * (1.0f - around);
            chase_look_at_.z = chase_look_at_.z * around + look_target.z * (1.0f - around);
            chase_look_at_.y = chase_look_at_.y * up + look_target.y * (1.0f - up);
            // The chase keeps going from here if the race starts again: its targets follow the eye.
            chase_eye_target_ = chase_eye_;
            chase_look_target_ = chase_look_at_;
        }
        else{
            if (!chase_started_){
                chase_started_ = true;
                chase_ground_ = target.y;
                chase_eye_target_ = Ogre::Vector3(target.x - forward.x * distance, target.y + chase_height_, target.z - forward.z * distance);
                chase_eye_ = chase_eye_target_;
                chase_look_target_ = Ogre::Vector3(target.x, target.y + chase_look_, target.z);
                chase_look_at_ = chase_look_target_;
            }
            chase_ground_ = chase_ground_ * keep(0.875f) + target.y * (1.0f - keep(0.875f));
            const float half = keep(0.5f);
            chase_eye_target_.x = chase_eye_target_.x * half + (target.x - forward.x * distance) * (1.0f - half);
            chase_eye_target_.z = chase_eye_target_.z * half + (target.z - forward.z * distance) * (1.0f - half);
            chase_eye_target_.y = chase_ground_ + chase_height_;
            chase_look_target_.x = target.x;
            chase_look_target_.z = target.z;
            chase_look_target_.y = chase_look_target_.y * keep(0.75f) + (target.y + chase_look_) * (1.0f - keep(0.75f));
            const float horizontal = keep(0.75f);
            const float vertical = keep(0.875f);
            chase_eye_.x = chase_eye_.x * horizontal + chase_eye_target_.x * (1.0f - horizontal);
            chase_eye_.z = chase_eye_.z * horizontal + chase_eye_target_.z * (1.0f - horizontal);
            chase_eye_.y = chase_eye_.y * vertical + chase_eye_target_.y * (1.0f - vertical);
            chase_look_at_.x = chase_look_at_.x * horizontal + chase_look_target_.x * (1.0f - horizontal);
            chase_look_at_.z = chase_look_at_.z * horizontal + chase_look_target_.z * (1.0f - horizontal);
            chase_look_at_.y = chase_look_at_.y * vertical + chase_look_target_.y * (1.0f - vertical);
        }
        const Ogre::Vector3 eye = chase_eye_;
        Ogre::Vector3 direction = chase_look_at_ - eye;
        direction.normalise();
        Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        camera->setPosition(eye);
        Ogre::Vector3 right = direction.crossProduct(Ogre::Vector3::UNIT_Y);
        right.normalise();
        camera->setOrientation(Ogre::Quaternion(right, right.crossProduct(direction), -direction));
        if (sky_node_ != nullptr) sky_node_->setPosition(eye);
    }

    Ogre::Vector3 ChocoboModule::HeadingToEngine(const int heading){
        // The heading is 0 towards -z of the file, which is +z of the engine, and grows towards +x.
        const float angle = heading * 2.0f * 3.14159265f / 4096.0f;
        return Ogre::Vector3(std::sin(angle), 0, std::cos(angle));
    }

    bool ChocoboModule::frameStarted(const Ogre::FrameEvent& event){
        if (!running_) return true;
        if (view_animation_ != nullptr)
            view_animation_->addTime(event.timeSinceLastFrame * ::Timer::getSingleton().GetGameTimeScale());
        if (preview_){
            for (Ogre::AnimationState* state : preview_animations_) state->addTime(event.timeSinceLastFrame * ::Timer::getSingleton().GetGameTimeScale());
            return true;
        }
        if (race_){
            const InputManager& input = InputManager::getSingleton();
            ChocoboRace::Input buttons;
            // The "left" edge of a guide of the track is the right one in the view (tested on the phone), and the
            // left button of the race goes towards it: the buttons are crossed so that each goes where it says.
            buttons.left = input.IsGameEventPressed("walk_right");
            buttons.right = input.IsGameEventPressed("walk_left");
            buttons.accelerate = input.IsGameEventPressed("EXTRA");
            buttons.brake = input.IsGameEventPressed("CANCEL");
            buttons.turbo = input.IsGameEventPressed("CONFIRM");
            race_time_ += ::Timer::getSingleton().GetGameFrameTime(event.timeSinceLastFrame);
            const float tick = 1.0f / ChocoboRace::TICKS_PER_SECOND;
            while (race_time_ >= tick){
                race_time_ -= tick;
                ++ clock_;
                if (!frozen_) race_->Tick(buttons);
            }
            frame_seconds_ = ::Timer::getSingleton().GetGameFrameTime(event.timeSinceLastFrame);
            UpdateRace();
            return true;
        }
        position_ += ::Timer::getSingleton().GetGameFrameTime(event.timeSinceLastFrame) * GUIDES_PER_SECOND;
        UpdateCamera();
        return true;
    }
}
