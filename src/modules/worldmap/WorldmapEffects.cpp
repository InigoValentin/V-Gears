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

#include <limits>
#include "modules/worldmap/WorldmapModule.h"
#include <cmath>
#include <OgreCamera.h>
#include <OgreEntity.h>
#include <OgreHardwarePixelBuffer.h>
#include <OgreManualObject.h>
#include <OgreRoot.h>
#include <OgreSceneManager.h>
#include <OgreMaterialManager.h>
#include <OgreSubEntity.h>
#include <OgreTechnique.h>
#include <OgreTextureManager.h>
#include <OgreSceneNode.h>
#include <OgreSkeletonInstance.h>
#include <OgreBone.h>
#include <OgreViewport.h>
#include "engine/entity/EntityManager.h"
#include "engine/entity/EntityModel.h"
#include "engine/graphics/CameraManager.h"
#include "engine/input/InputManager.h"
#include "modules/worldmap/WorldmapData.h"

namespace VGears {

    using namespace Ogre;

    /// Size of the world map in meshes.
    static const float MAP_MESHES_X = 36.0f;
    static const float MAP_MESHES_Z = 28.0f;
    /// Part of the colour of the world that a light of the map changes.
    static const float LIGHT_SHARE = 0.5f;

    void WorldmapModule::SetEntityHeight(const char* entity_name, const float height, const bool absolute){
        if (entity_name == nullptr) return;
        ::Entity* entity = EntityManager::getSingleton().GetEntity(entity_name);
        if (entity == nullptr) return;
        Ogre::Vector3 position = entity->GetPosition();
        if (absolute){
            absolute_height_entities_.insert(entity_name);
            position.y = height;
        }
        else{
            absolute_height_entities_.erase(entity_name);
            Ogre::Vector3 surface;
            if (!FindWalkableSurface(position, surface, false, false)) return;
            position.y = surface.y + height;
        }
        entity->SetPosition(position);
        // The same for the height of the flight.
        if (entity == flight_entity_) flight_y_ = position.y;
    }

    void WorldmapModule::PlayWorldAnimation(const char* entity_name, const int index, const bool loop){
        if (entity_name == nullptr) return;
        EntityModel* entity
          = dynamic_cast<EntityModel*>(EntityManager::getSingleton().GetEntity(entity_name));
        if (entity == nullptr) return;
        const ::Entity::AnimationPlayType type = loop ? ::Entity::PLAY_LOOPED : ::Entity::PLAY_ONCE;
        if (entity == player_entity_){
            // Cloud on foot has the model of the fields: the one of the world, which has the jumps, is
            // the rider of the Chocobo, shown in its place until the walking animation comes back.
            if (chocobo_rider_ == nullptr) return;
            if (index <= 0){
                if (cloud_animating_){
                    cloud_animating_ = false;
                    chocobo_rider_->SetVisible(false);
                    player_entity_->SetVisible(true);
                }
                return;
            }
            if (EntityManager::getSingleton().ScriptGetPlayerEntity() != player_entity_) return;
            const Ogre::String name = chocobo_rider_->GetAnimationName(index);
            if (name.empty()) return;
            cloud_animating_ = true;
            player_entity_->SetVisible(false);
            chocobo_rider_->SetVisible(true);
            chocobo_rider_->PlayAnimation(name, ::Entity::AUTO_ANIMATION, type, 0, -1);
            return;
        }
        if (index < 0){
            scripted_animations_.erase(entity);
            return;
        }
        const Ogre::String name = entity->GetAnimationName(index);
        if (name.empty()) return;
        // The first animation, in a loop, is the normal one: the module animates the vehicle again.
        if (index == 0 && loop) scripted_animations_.erase(entity);
        else scripted_animations_.insert(entity);
        entity->UnfreezeAnimation();
        entity->PlayAnimation(name, ::Entity::AUTO_ANIMATION, type, 0, -1);
    }

    void WorldmapModule::SetScreenShake(const bool shake){screen_shake_ = shake;}

    void WorldmapModule::SetCameraOverride(const float distance, const float pitch_degrees){
        camera_override_distance_ = distance;
        camera_override_pitch_ = pitch_degrees;
    }

    void WorldmapModule::SetChocoboLure(const int lure){encounters_.SetChocoboLure(lure);}

    void WorldmapModule::SetYuffieLevel(const int level){encounters_.SetYuffieLevel(level);}

    /// A white texture, for the texture units that only add a colour.
    /// The texture is set with its pointer: by name, it isn't found from the materials of other groups.
    static Ogre::TexturePtr WhiteTexture(){
        const Ogre::String name = "WorldMapWhite";
        Ogre::TextureManager& manager = Ogre::TextureManager::getSingleton();
        Ogre::TexturePtr texture = manager.getByName(name, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
        if (!texture.isNull()) return texture;
        texture = manager.createManual(
          name, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME, Ogre::TEX_TYPE_2D, 1, 1, 0,
          Ogre::PF_BYTE_RGBA, Ogre::TU_STATIC
        );
        Ogre::uint32 white = 0xffffffff;
        texture->getBuffer()->blitFromMemory(Ogre::PixelBox(1, 1, 1, Ogre::PF_A8R8G8B8, &white));
        return texture;
    }

    void WorldmapModule::SetEntityColour(
      const char* entity_name, const float red, const float green, const float blue
    ){
        if (entity_name == nullptr) return;
        EntityModel* entity
          = dynamic_cast<EntityModel*>(EntityManager::getSingleton().GetEntity(entity_name));
        if (entity == nullptr) return;
        const Ogre::ColourValue added(std::max(red, 0.0f), std::max(green, 0.0f), std::max(blue, 0.0f));
        const Ogre::ColourValue taken(std::max(-red, 0.0f), std::max(-green, 0.0f), std::max(-blue, 0.0f));
        Ogre::Entity* model = entity->GetModel();
        for (unsigned int i = 0; i < model->getNumSubEntities(); ++ i){
            Ogre::SubEntity* sub_entity = model->getSubEntity(i);
            // The materials are shared between the models: the entity needs its own, made from the first one.
            Ogre::String original = sub_entity->getMaterialName();
            const Ogre::String suffix = "/colour/" + Ogre::String(entity_name);
            const size_t at = original.find(suffix);
            if (at != Ogre::String::npos) original = original.substr(0, at);
            const Ogre::String own = original + suffix;
            Ogre::MaterialPtr material = Ogre::MaterialManager::getSingleton().getByName(own);
            if (material.isNull()){
                Ogre::MaterialPtr base = sub_entity->getMaterial();
                material = base->clone(own);
            }
            Ogre::Pass* pass = material->getTechnique(0)->getPass(0);
            // Two texture units after the ones of the model: one adds the colour and the other takes it away.
            const unsigned short count = pass->getNumTextureUnitStates();
            if (count < 2 || pass->getTextureUnitState(count - 1)->getName() != "colour_taken"){
                for (const char* unit_name : {"colour_added", "colour_taken"}){
                    Ogre::TextureUnitState* unit = pass->createTextureUnitState();
                    unit->setTexture(WhiteTexture());
                    unit->setName(unit_name);
                }
            }
            const unsigned short units = pass->getNumTextureUnitStates();
            pass->getTextureUnitState(units - 2)->setColourOperationEx(
              Ogre::LBX_ADD, Ogre::LBS_CURRENT, Ogre::LBS_MANUAL, Ogre::ColourValue::White, added
            );
            pass->getTextureUnitState(units - 1)->setColourOperationEx(
              Ogre::LBX_SUBTRACT, Ogre::LBS_CURRENT, Ogre::LBS_MANUAL, Ogre::ColourValue::White, taken
            );
            sub_entity->setMaterial(material);
        }
    }

    void WorldmapModule::SetWake(const float x, const float z, const float heading, const bool visible){
        if (!visible){
            particles_.ClearWake();
            return;
        }
        Ogre::Vector3 surface;
        if (FindWalkableSurface(Ogre::Vector3(x, 0.0f, z), surface, false, false)){
            particles_.AddWake(surface, heading);
        }
    }

    bool WorldmapModule::FindModelFront(
      EntityModel* entity, const Ogre::Vector3& forward, Ogre::Vector3& front
    ){
        Ogre::Entity* model = entity->GetModel();
        Ogre::SkeletonInstance* skeleton = model->getSkeleton();
        if (skeleton == nullptr || skeleton->getNumBones() == 0) return false;
        // The bones as they are in the current frame of the animation.
        model->_updateAnimation();
        float best = -std::numeric_limits<float>::max();
        for (unsigned short i = 0; i < skeleton->getNumBones(); ++ i){
            const Ogre::Vector3 bone
              = model->_getParentNodeFullTransform() * skeleton->getBone(i)->_getDerivedPosition();
            const float ahead = bone.dotProduct(forward);
            if (ahead > best){
                best = ahead;
                front = bone;
            }
        }
        return true;
    }

    void WorldmapModule::PlayEntityEffect(const char* entity_name, const int effect){
        if (entity_name == nullptr) return;
        EntityModel* entity
          = dynamic_cast<EntityModel*>(EntityManager::getSingleton().GetEntity(entity_name));
        if (entity == nullptr) return;
        const Ogre::Radian heading
          = entity->GetModel()->getParentSceneNode()->getParentSceneNode()->getOrientation().getYaw();
        // The beams come out of the front of the model, which isn't where its position is: the one of the
        // Ultimate Weapon is at its tail.
        Ogre::Vector3 position = entity->GetPosition();
        const bool beam = effect == 4 || effect == 5;
        const bool from_front = beam && FindModelFront(
          entity, Ogre::Vector3(Ogre::Math::Sin(heading), 0.0f, Ogre::Math::Cos(heading)), position
        );
        particles_.Spawn(effect, position, heading.valueRadians(), entity == highwind_entity_, from_front);
    }

    void WorldmapModule::StartEntityTrail(
      const int slot, const char* entity_name, const int effect, const int interval
    ){
        if (entity_name != nullptr) particles_.StartTrail(slot, entity_name, effect, interval);
    }

    void WorldmapModule::StopEntityTrail(const int slot){particles_.StopTrail(slot);}

    /// The colour of 0xRRGGBB.
    static Ogre::ColourValue FromRgb(const int rgb){
        return Ogre::ColourValue(
          ((rgb >> 16) & 0xff) / 255.0f, ((rgb >> 8) & 0xff) / 255.0f, (rgb & 0xff) / 255.0f
        );
    }

    void WorldmapModule::SetPointLight(
      const float amount, const int ambient, const int sky_top, const int sky_horizon
    ){
        const float light = std::max(0.0f, std::min(amount, 1.0f));
        sky_.SetLight(light, FromRgb(sky_top), FromRgb(sky_horizon));
        // The fog has the colour of the horizon.
        if (frame_listener_attached_ && !paused_for_battle_) ApplyFog(true);
        // The world takes the colour of the light, from white (no change). ff7.exe (0x74B259) changes the
        // colour of one light of the world to it, and what the rest of the light gives stays: here, half of
        // the colour of the world.
        const Ogre::ColourValue colour
          = FromRgb(ambient) * LIGHT_SHARE + Ogre::ColourValue::White * (1.0f - LIGHT_SHARE);
        SetWorldTint(Ogre::ColourValue(
          1.0f - light * (1.0f - colour.r), 1.0f - light * (1.0f - colour.g), 1.0f - light * (1.0f - colour.b)
        ));
    }

    void WorldmapModule::SetWorldTint(const Ogre::ColourValue& colour){
        const bool white = colour.r > 0.99f && colour.g > 0.99f && colour.b > 0.99f;
        if (white){
            if (tint_ != nullptr) tint_->setVisible(false);
            return;
        }
        const char* material_name = "WorldMapTint";
        if (Ogre::MaterialManager::getSingleton().getByName(material_name).isNull()){
            Ogre::MaterialPtr material = Ogre::MaterialManager::getSingleton().create(
              material_name, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME
            );
            Ogre::Pass* pass = material->getTechnique(0)->getPass(0);
            pass->setLightingEnabled(false);
            pass->setFog(true);
            pass->setDepthWriteEnabled(false);
            pass->setDepthCheckEnabled(false);
            pass->setCullingMode(Ogre::CULL_NONE);
            // The picture is multiplied by the colour.
            pass->setSceneBlending(Ogre::SBT_MODULATE);
            pass->setVertexColourTracking(Ogre::TVC_DIFFUSE);
        }
        if (tint_ == nullptr){
            Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
            tint_ = scene->createManualObject("WorldMapTint");
            tint_->setDynamic(true);
            tint_->setUseIdentityProjection(true);
            tint_->setUseIdentityView(true);
            // After the world, before the map and the user interface.
            tint_->setRenderQueueGroup(Ogre::RENDER_QUEUE_OVERLAY - 2);
            scene->getRootSceneNode()->createChildSceneNode("WorldMapTintNode")->attachObject(tint_);
        }
        tint_->clear();
        tint_->begin(material_name, Ogre::RenderOperation::OT_TRIANGLE_LIST);
        for (const Ogre::Vector2& corner : {
          Ogre::Vector2(-1, -1), Ogre::Vector2(1, -1), Ogre::Vector2(1, 1), Ogre::Vector2(-1, 1)
        }){
            tint_->position(corner.x, corner.y, 0);
            tint_->colour(colour);
        }
        tint_->quad(0, 1, 2, 3);
        tint_->end();
        // It covers the screen wherever the camera looks. Set after the vertices, which give the object a
        // box of their own, around the origin of the world.
        Ogre::AxisAlignedBox infinite;
        infinite.setInfinite();
        tint_->setBoundingBox(infinite);
        tint_->setVisible(true);
    }

    void WorldmapModule::SetSkyMeteor(const bool meteor){sky_meteor_ = meteor;}

    void WorldmapModule::ResetEffects(){
        screen_shake_ = false;
        camera_override_distance_ = 0.0f;
        scripted_animations_.clear();
        // Some particles go on until the map is loaded again.
        particles_.Clear();
        if (cloud_animating_ && player_entity_ != nullptr){
            cloud_animating_ = false;
            if (chocobo_rider_ != nullptr) chocobo_rider_->SetVisible(false);
            player_entity_->SetVisible(
              EntityManager::getSingleton().ScriptGetPlayerEntity() == player_entity_
            );
        }
    }

    void WorldmapModule::ApplyScreenShake(Ogre::Camera* camera){
        if (!screen_shake_) return;
        // ff7.exe (0x7446de) moves the picture up to 2 pixels to the sides and 4 up and down, of a screen of
        // 320 x 240.
        const Ogre::Radian pixel = camera->getFOVy() / 240.0f;
        camera->yaw(pixel * Ogre::Math::RangeRandom(-2.0f, 1.0f));
        camera->pitch(pixel * Ogre::Math::RangeRandom(-4.0f, 2.0f));
    }

    void WorldmapModule::UpdateScenery(const float delta_time){
        Ogre::Camera* camera = CameraManager::getSingleton().GetCurrentCamera();
        ::Entity* active_entity = EntityManager::getSingleton().ScriptGetPlayerEntity();
        if (camera == nullptr || active_entity == nullptr) return;
        // Only the overworld has sky and map.
        particles_.Update(delta_time, camera);
        if (map_id_ != 0){
            sky_.Hide();
            minimap_.Hide();
            return;
        }
        sky_.Show(sky_meteor_);
        sky_.Update(camera->getDerivedPosition());

        InputManager& input = InputManager::getSingleton();
        const bool select_pressed = input.IsGameEventPressed("SELECT");
        if (select_pressed && !select_was_pressed_) minimap_.Toggle();
        select_was_pressed_ = select_pressed;
        EntityModel* model = dynamic_cast<EntityModel*>(active_entity);
        if (model == nullptr) return;
        const Ogre::Vector3 position = model->GetPosition();
        const float mesh = From16BitFixedPoint(8182);
        const Ogre::Vector3 view = camera->getDerivedDirection();
        const Ogre::Radian heading = Ogre::Math::ATan2(view.x, view.z);
        Ogre::Viewport* viewport = camera->getViewport();
        const float aspect = viewport != nullptr && viewport->getActualHeight() > 0
          ? static_cast<float>(viewport->getActualWidth()) / viewport->getActualHeight() : 4.0f / 3.0f;
        minimap_.Show(
          position.x / (MAP_MESHES_X * mesh), position.z / (MAP_MESHES_Z * mesh), heading.valueRadians(), aspect
        );
    }

    void WorldmapModule::HideScenery(){
        sky_.Hide();
        minimap_.Hide();
        particles_.Hide();
        if (tint_ != nullptr) tint_->setVisible(false);
    }

} // namespace VGears
