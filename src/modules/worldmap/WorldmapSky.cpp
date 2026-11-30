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

    /// Radius of the sky around the camera, in world units. It is drawn behind everything.
    static const float RADIUS = 100.0f;
    /// Sides of the dome.
    static const int SIDES = 32;
    /// Times that the strip of clouds goes around the horizon.
    static const float CLOUD_REPEATS = 4.0f;
    /// How opaque the clouds are.
    static const float CLOUD_OPACITY = 0.5f;

    /// Material without lights that doesn't hide what is drawn later.
    static MaterialPtr SkyMaterial(const std::string& name, const std::string& texture){
        MaterialPtr material = MaterialManager::getSingleton().getByName(name);
        if (!material.isNull()) return material;
        material = MaterialManager::getSingleton().create(name, ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
        Pass* pass = material->getTechnique(0)->getPass(0);
        pass->setLightingEnabled(false);
        // The fog of the world fades things into the sky, not the sky itself.
        pass->setFog(true);
        pass->setDepthWriteEnabled(false);
        pass->setDepthCheckEnabled(false);
        pass->setCullingMode(CULL_NONE);
        if (!texture.empty()){
            TextureUnitState* unit = pass->createTextureUnitState(LoadKeyedWorldMapTexture(texture));
            unit->setTextureFiltering(TFO_NONE);
            pass->setSceneBlending(SBT_TRANSPARENT_ALPHA);
            pass->setAlphaRejectSettings(CMPF_GREATER, 0);
        }
        return material;
    }

    /// Point of the sky at an angle around the vertical axis and an elevation, both in radians.
    static Vector3 SkyPoint(const float around, const float elevation){
        return Vector3(
          std::sin(around) * std::cos(elevation), std::sin(elevation), std::cos(around) * std::cos(elevation)
        ) * RADIUS;
    }

    /// Creates an object of the sky, attached to the scene.
    static ManualObject* CreateSkyObject(const std::string& name, const int render_queue){
        SceneManager* scene = Root::getSingleton().getSceneManager("Scene");
        ManualObject* object = scene->createManualObject(name);
        object->setRenderQueueGroup(render_queue);
        AxisAlignedBox infinite;
        infinite.setInfinite();
        object->setBoundingBox(infinite);
        scene->getRootSceneNode()->createChildSceneNode(name + "Node")->attachObject(object);
        return object;
    }

    void WorldmapSky::Show(const bool meteor){
        try{
            if (dome_ == nullptr){
                dome_ = CreateSkyObject("WorldMapSkyDome", RENDER_QUEUE_SKIES_EARLY);
                dome_->setDynamic(true);
                BuildDome();

                clouds_ = CreateSkyObject("WorldMapSkyClouds", RENDER_QUEUE_SKIES_EARLY + 1);
                const MaterialPtr cloud_material = SkyMaterial("WorldMapSkyClouds", "wm_kumo");
                // The clouds let the sky be seen through them.
                cloud_material->getTechnique(0)->getPass(0)->getTextureUnitState(0)->setAlphaOperation(
                  LBX_MODULATE, LBS_TEXTURE, LBS_MANUAL, 1.0f, CLOUD_OPACITY
                );
                clouds_->begin(cloud_material->getName(), RenderOperation::OT_TRIANGLE_LIST);
                for (int side = 0; side <= SIDES; ++ side){
                    const float u = side * CLOUD_REPEATS / SIDES;
                    clouds_->position(SkyPoint(side * Math::TWO_PI / SIDES, 0.22f));
                    clouds_->textureCoord(u, 0.0f);
                    clouds_->position(SkyPoint(side * Math::TWO_PI / SIDES, 0.0f));
                    clouds_->textureCoord(u, 1.0f);
                }
                for (int side = 0; side < SIDES; ++ side){
                    clouds_->quad(side * 2, side * 2 + 1, side * 2 + 3, side * 2 + 2);
                }
                clouds_->end();

                // The Meteor is in the north.
                meteor_ = CreateSkyObject("WorldMapSkyMeteor", RENDER_QUEUE_SKIES_EARLY + 2);
                meteor_->begin(
                  SkyMaterial("WorldMapSkyMeteor", "meteo")->getName(), RenderOperation::OT_TRIANGLE_LIST
                );
                const float around = Math::PI;
                const Vector2 corners[] = {Vector2(0, 0), Vector2(1, 0), Vector2(1, 1), Vector2(0, 1)};
                for (const Vector2& corner : corners){
                    meteor_->position(SkyPoint(around + (0.5f - corner.x) * 1.1f, 0.24f - corner.y * 0.22f));
                    meteor_->textureCoord(corner.x, corner.y);
                }
                meteor_->quad(0, 3, 2, 1);
                meteor_->end();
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

    void WorldmapSky::BuildDome(){
        if (dome_ == nullptr) return;
        // The colours of the top and of the horizon are the ones that ff7.exe starts with (0x95B218). A light
        // of the map changes them. Under the horizon it is all of its colour, which the far land fades into.
        const ColourValue top = ColourValue(0.0f, 0.0f, 1.0f) * (1.0f - light_) + light_top_ * light_;
        const ColourValue horizon = GetHorizonColour();
        const float elevations[] = {-1.5f, -0.35f, 0.0f, 0.12f, 0.5f, 1.5f};
        const ColourValue colours[] = {
            horizon, horizon, horizon, horizon * 0.5f + top * 0.5f,
            horizon * 0.15f + top * 0.85f, top * 0.7f
        };
        dome_->clear();
        dome_->begin(SkyMaterial("WorldMapSkyDome", "")->getName(), RenderOperation::OT_TRIANGLE_LIST);
        for (int ring = 0; ring < 6; ++ ring){
            for (int side = 0; side <= SIDES; ++ side){
                dome_->position(SkyPoint(side * Math::TWO_PI / SIDES, elevations[ring]));
                ColourValue colour = colours[ring];
                colour.a = 1.0f;
                dome_->colour(colour);
            }
        }
        for (int ring = 0; ring < 5; ++ ring){
            for (int side = 0; side < SIDES; ++ side){
                const int a = ring * (SIDES + 1) + side;
                const int b = a + SIDES + 1;
                dome_->quad(a, a + 1, b + 1, b);
            }
        }
        dome_->end();
    }

    void WorldmapSky::SetLight(const float amount, const ColourValue& top, const ColourValue& horizon){
        if (amount == light_ && top == light_top_ && horizon == light_horizon_) return;
        light_ = amount;
        light_top_ = top;
        light_horizon_ = horizon;
        BuildDome();
    }

    void WorldmapSky::Hide(){
        for (ManualObject* object : {dome_, clouds_, meteor_}) if (object != nullptr) object->setVisible(false);
    }

    void WorldmapSky::Update(const Vector3& camera_position){
        for (ManualObject* object : {dome_, clouds_, meteor_}){
            if (object != nullptr) object->getParentSceneNode()->setPosition(camera_position);
        }
    }
} // namespace VGears
