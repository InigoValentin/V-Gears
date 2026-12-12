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

#include "modules/worldmap/WorldmapSky.h"
#include <cmath>
#include <algorithm>
#include <OgreCamera.h>
#include <OgreException.h>
#include <OgreLogManager.h>
#include <OgreManualObject.h>
#include <OgreMaterialManager.h>
#include <OgreRoot.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreTechnique.h>
#include <OgreTextureManager.h>
#include "modules/worldmap/WorldmapTextures.h"

namespace VGears {

    using namespace Ogre;

    /// Rows of the screen of ff7.exe. The sky is placed in them, and they are as high as the screen.
    static const float SCREEN_ROWS = 240.0f;
    /// Rows of the horizon of the sky under the point that it is placed by (0x74a38a).
    static const float HORIZON_DROP = 26.0f;
    /// Distance ahead of the target of the point of the horizon, in units of the game (0x74a2e7).
    static const float HORIZON_DISTANCE = 16384.0f;
    /// Rows over the top of the screen where the gradient starts with the colour of the top (0x74a42d).
    static const float GRADIENT_ABOVE = 24.0f;
    /// Rows of the bottom of the clouds over the horizon, without the bend: 44 up, then 40 down (0x74a9a5).
    static const float CLOUD_RISE = 4.0f;
    /// Height of the clouds and of the Meteor, in rows (0x74aacf), the height of their textures.
    static const float CLOUD_HEIGHT = 64.0f;
    /// Width of the texture of the clouds, which repeats, in pixels.
    static const float CLOUD_WIDTH = 256.0f;
    /// Column of the texture of the clouds at the middle of the screen, without scroll (0x74aab2).
    static const float CLOUD_COLUMN = 96.0f;
    /// How opaque the clouds are.
    static const float CLOUD_OPACITY = 0.5f;
    /// Rows of the bottom of the Meteor over the bottom of the clouds (0x74ab58).
    static const float METEOR_RISE = 48.0f;
    /// Width of the Meteor, in rows, and of its part of the texture, in pixels (0x74ab47, 0x95b258).
    static const float METEOR_WIDTH = 144.0f;
    /// Width of the texture of the Meteor, in pixels.
    static const float METEOR_TEXTURE_WIDTH = 256.0f;

    /// Material without lights or fog that doesn't hide what is drawn later.
    static MaterialPtr SkyMaterial(const std::string& name, const std::string& texture){
        MaterialPtr material = MaterialManager::getSingleton().getByName(name);
        if (!material.isNull()) return material;
        material = MaterialManager::getSingleton().create(name, ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
        Pass* pass = material->getTechnique(0)->getPass(0);
        pass->setLightingEnabled(false);
        // The colours are the ones of the vertices. The generator of shaders (Android) only takes them if it is told.
        pass->setVertexColourTracking(TVC_DIFFUSE);
        // The fog of the world fades things into the sky, not the sky itself.
        pass->setFog(true);
        pass->setDepthWriteEnabled(false);
        pass->setDepthCheckEnabled(false);
        pass->setCullingMode(CULL_NONE);
        if (!texture.empty()){
            TextureUnitState* unit = pass->createTextureUnitState(LoadKeyedWorldMapTexture(texture));
            unit->setTextureFiltering(TFO_NONE);
            unit->setTextureAddressingMode(TextureUnitState::TAM_WRAP);
            pass->setSceneBlending(SBT_TRANSPARENT_ALPHA);
            pass->setAlphaRejectSettings(CMPF_GREATER, 0);
        }
        return material;
    }

    /// Creates an object of the sky, drawn on the screen, attached to the scene.
    static ManualObject* CreateSkyObject(const std::string& name, const int render_queue){
        SceneManager* scene = Root::getSingleton().getSceneManager("Scene");
        ManualObject* object = scene->createManualObject(name);
        object->setRenderQueueGroup(render_queue);
        object->setUseIdentityProjection(true);
        object->setUseIdentityView(true);
        object->setDynamic(true);
        AxisAlignedBox infinite;
        infinite.setInfinite();
        object->setBoundingBox(infinite);
        scene->getRootSceneNode()->createChildSceneNode(name + "Node")->attachObject(object);
        return object;
    }

    /**
     * Fills an object with a rectangle of the screen.
     *
     * @param[in] object The object, with one section, or none yet.
     * @param[in] material Material of the rectangle.
     * @param[in] left Left side, in rows from the middle of the screen.
     * @param[in] right Right side, in rows from the middle of the screen.
     * @param[in] top Top, in rows from the top of the screen.
     * @param[in] bottom Bottom, in rows from the top of the screen.
     * @param[in] uv Texture coordinates of the top left corner and of the bottom right one.
     * @param[in] top_colour Colour of the top.
     * @param[in] bottom_colour Colour of the bottom.
     * @param[in] screen_width Width of the screen, in rows.
     */
    static void FillRectangle(
      ManualObject* object, const std::string& material, const float left, const float right, const float top,
      const float bottom, const Vector4& uv, const ColourValue& top_colour, const ColourValue& bottom_colour,
      const float screen_width
    ){
        if (object->getNumSections() == 0) object->begin(material, RenderOperation::OT_TRIANGLE_LIST);
        else object->beginUpdate(0);
        const float half_width = screen_width / 2.0f;
        const float half_height = SCREEN_ROWS / 2.0f;
        const float x[] = {left / half_width, right / half_width};
        const float y[] = {1.0f - top / half_height, 1.0f - bottom / half_height};
        const float u[] = {uv.x, uv.z};
        const float v[] = {uv.y, uv.w};
        for (int row = 0; row < 2; ++ row){
            for (int column = 0; column < 2; ++ column){
                object->position(x[column], y[row], 0.0f);
                object->textureCoord(u[column], v[row]);
                object->colour(row == 0 ? top_colour : bottom_colour);
            }
        }
        object->quad(0, 2, 3, 1);
        object->end();
    }

    void WorldmapSky::Show(const bool meteor){
        try{
            if (dome_ == nullptr){
                dome_ = CreateSkyObject("WorldMapSkyDome", RENDER_QUEUE_SKIES_EARLY);
                BuildGradient();
                clouds_ = CreateSkyObject("WorldMapSkyClouds", RENDER_QUEUE_SKIES_EARLY + 1);
                const MaterialPtr cloud_material = SkyMaterial("WorldMapSkyClouds", "wm_kumo");
                // The clouds let the sky be seen through them.
                cloud_material->getTechnique(0)->getPass(0)->getTextureUnitState(0)->setAlphaOperation(
                  LBX_MODULATE, LBS_TEXTURE, LBS_MANUAL, 1.0f, CLOUD_OPACITY
                );
                meteor_ = CreateSkyObject("WorldMapSkyMeteor", RENDER_QUEUE_SKIES_EARLY + 2);
                SkyMaterial("WorldMapSkyMeteor", "meteo");
            }
            dome_->setVisible(true);
            clouds_->setVisible(true);
            meteor_->setVisible(meteor);
        }
        catch (const Ogre::Exception& exception){
            LogManager::getSingleton().logMessage("Can't create the sky of the world map: "
              + exception.getDescription());
        }
    }

    ColourValue WorldmapSky::GetHorizonColour() const{
        ColourValue colour = ColourValue(250 / 255.0f, 1.0f, 1.0f) * (1.0f - light_) + light_horizon_ * light_;
        colour.a = 1.0f;
        return colour;
    }

    void WorldmapSky::BuildGradient(){
        if (dome_ == nullptr) return;
        // The colours of the top and of the horizon are the ones that ff7.exe starts with (0x95b218). A light of the
        // map changes them. From the top, a bit over the screen, to the horizon; under it all of the colour of the
        // horizon, which the far land fades into.
        ColourValue top = ColourValue(0.0f, 0.0f, 1.0f) * (1.0f - light_) + light_top_ * light_;
        top.a = 1.0f;
        const ColourValue horizon = GetHorizonColour();
        const std::string material = SkyMaterial("WorldMapSkyDome", "")->getName();
        const float half_width = screen_width_ / 2.0f;
        const float top_row = -GRADIENT_ABOVE;
        // The horizon can be over the top of the screen: the colour where the screen starts is then the one of the
        // horizon.
        const float horizon_row = std::max(horizon_row_, top_row + 1.0f);
        if (dome_->getNumSections() == 0) dome_->begin(material, RenderOperation::OT_TRIANGLE_LIST);
        else dome_->beginUpdate(0);
        const float rows[] = {top_row, horizon_row, std::max(horizon_row, SCREEN_ROWS) + 1.0f};
        const ColourValue colours[] = {top, horizon, horizon};
        for (int row = 0; row < 3; ++ row){
            for (const float side : {-half_width, half_width}){
                dome_->position(side / half_width, 1.0f - rows[row] / (SCREEN_ROWS / 2.0f), 0.0f);
                dome_->colour(colours[row]);
            }
        }
        dome_->quad(0, 2, 3, 1);
        dome_->quad(2, 4, 5, 3);
        dome_->end();
    }

    void WorldmapSky::SetLight(const float amount, const ColourValue& top, const ColourValue& horizon){
        if (amount == light_ && top == light_top_ && horizon == light_horizon_) return;
        light_ = amount;
        light_top_ = top;
        light_horizon_ = horizon;
        BuildGradient();
    }

    void WorldmapSky::Hide(){
        for (ManualObject* object : {dome_, clouds_, meteor_}) if (object != nullptr) object->setVisible(false);
    }

    float WorldmapSky::GetHorizonRow(const Camera* camera, const Vector3& target){
        Vector3 ahead = camera->getDerivedDirection();
        ahead.y = 0.0f;
        if (ahead.isZeroLength()) return -SCREEN_ROWS;
        ahead.normalise();
        const Vector4 point = camera->getProjectionMatrix() * (
          camera->getViewMatrix() * Vector4(target + ahead * (HORIZON_DISTANCE / 4096.0f))
        );
        // Behind the camera: the horizon is over the screen.
        if (point.w <= 0.0f) return -SCREEN_ROWS;
        return (1.0f - point.y / point.w) * SCREEN_ROWS / 2.0f + HORIZON_DROP;
    }

    void WorldmapSky::Update(const Camera* camera, const Vector3& target, const float bend_start){
        if (dome_ == nullptr || camera == nullptr) return;
        screen_width_ = SCREEN_ROWS * camera->getAspectRatio();
        horizon_row_ = GetHorizonRow(camera, target);
        BuildGradient();

        // The direction of the camera, in units of the game, 0 to the north (where the camera looks with no yaw)
        // and more to the right.
        const Vector3 direction = camera->getDerivedDirection();
        const float yaw = std::atan2(direction.x, -direction.z) * 4096.0f / Math::TWO_PI;
        // The clouds scroll with the turns of the camera (0x74a9b6), less when the ground bends closer.
        if (cloud_yaw_set_){
            float turn = yaw - cloud_yaw_;
            if (turn > 2048.0f) turn -= 4096.0f;
            else if (turn < -2048.0f) turn += 4096.0f;
            cloud_scroll_ = std::fmod(cloud_scroll_ - turn * bend_start / 10000.0f, CLOUD_WIDTH);
            if (cloud_scroll_ < 0.0f) cloud_scroll_ += CLOUD_WIDTH;
        }
        cloud_yaw_ = yaw;
        cloud_yaw_set_ = true;

        // The clouds are over the horizon, higher when the ground bends further (0x74a9a0), and the texture repeats
        // across the screen.
        const float half_width = screen_width_ / 2.0f;
        const float cloud_bottom = horizon_row_ - CLOUD_RISE - std::floor(std::max(bend_start, 1.0f) / 256.0f);
        const float first_column = -half_width - (cloud_scroll_ - CLOUD_COLUMN);
        const ColourValue white = ColourValue::White;
        FillRectangle(
          clouds_, "WorldMapSkyClouds", -half_width, half_width, cloud_bottom - CLOUD_HEIGHT, cloud_bottom,
          Vector4(first_column / CLOUD_WIDTH, 0.0f, (first_column + screen_width_) / CLOUD_WIDTH, 1.0f),
          white, white, screen_width_
        );

        // The Meteor is in the north, and moves across the screen with the turns, less when the ground bends closer
        // (0x74ab11).
        const float meteor_left = -yaw * (bend_start - 500.0f) / 10000.0f - METEOR_WIDTH / 2.0f;
        const float meteor_bottom = cloud_bottom - METEOR_RISE;
        FillRectangle(
          meteor_, "WorldMapSkyMeteor", meteor_left, meteor_left + METEOR_WIDTH, meteor_bottom - CLOUD_HEIGHT,
          meteor_bottom, Vector4(0.0f, 0.0f, METEOR_WIDTH / METEOR_TEXTURE_WIDTH, 1.0f), white, white,
          screen_width_
        );
    }
} // namespace VGears
