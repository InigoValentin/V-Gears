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

#include <cmath>
#include <OgreManualObject.h>
#include <OgreMaterialManager.h>
#include <OgreRoot.h>
#include <OgreSceneManager.h>
#include "engine/graphics/CameraManager.h"
#include "modules/minigame/SnowboardSky.h"

namespace VGears{

    namespace{

        const int TURN = 4096;
        const char* const COLOUR_MATERIAL = "snowboard/colour";
        const char* const MATERIAL_PREFIX = "snowboard/";
        const char* const SKY_SUFFIX = "/sky";

        /** An angle in 4096ths of a turn, from -2048 to 2047, as the 12 bits ff7.exe keeps of it. */
        int Wrap(const int angle){return ((angle % TURN) + TURN + TURN / 2) % TURN - TURN / 2;}

        /** Shifts right as the processor does, rounding down. */
        int Shift(const int value, const int shift){return value >= 0 ? value >> shift : -((-value + (1 << shift) - 1) >> shift);}
    }

    std::vector<SnowboardSky::Quad> SnowboardSky::Layout(const Settings& settings, const int yaw, const int pitch){
        std::vector<Quad> quads;
        const int top = -Shift(Wrap(pitch), settings.angle_shift) + settings.panorama_top;
        const int base = top + settings.band_offset;
        for (const Band& band : settings.bands){
            Quad quad;
            quad.left = -HALF_WIDTH;
            quad.right = HALF_WIDTH;
            quad.top = static_cast<float>(base + band.top);
            quad.bottom = quad.top + band.height;
            quad.top_colour = band.top_colour;
            quad.bottom_colour = band.bottom_colour;
            quads.push_back(quad);
        }
        const int textures = static_cast<int>(settings.panorama.size());
        if (textures == 0 || settings.panorama_width <= 0 || settings.strip_width <= 0) return quads;
        const int texture_width = settings.panorama_width / textures;
        if (texture_width <= 0) return quads;
        // The column of the panorama at the left of the screen, and where its piece starts.
        int column = ((settings.panorama_width - Shift(Wrap(yaw), settings.angle_shift)) % settings.panorama_width
          + settings.panorama_width) % settings.panorama_width;
        int x = -(column % settings.strip_width) - HALF_WIDTH;
        column -= column % settings.strip_width;
        for (; x < HALF_WIDTH; x += settings.strip_width){
            Quad quad;
            quad.left = static_cast<float>(x);
            quad.right = static_cast<float>(x + settings.strip_width);
            quad.top = static_cast<float>(top);
            quad.bottom = static_cast<float>(top + settings.strip_height);
            quad.texture = column / texture_width;
            quad.u_left = static_cast<float>(column % texture_width) / texture_width;
            quad.u_right = quad.u_left + static_cast<float>(settings.strip_width) / texture_width;
            quads.push_back(quad);
            column = (column + settings.strip_width) % settings.panorama_width;
        }
        return quads;
    }

    void SnowboardSky::Angles(const Ogre::Vector3& direction, int& yaw, int& pitch){
        // The PlayStation has y down and z away from the viewer; ff7.exe's camera looks along z turned by yaw, so
        // that it looks along (-sin yaw, cos yaw) on the ground.
        const Ogre::Vector3 look = direction.normalisedCopy();
        const float x = look.x;
        const float y = -look.y;
        const float z = -look.z;
        const float to_units = TURN / Ogre::Math::TWO_PI;
        yaw = static_cast<int>(std::lround(std::atan2(-x, z) * to_units));
        pitch = static_cast<int>(std::lround(std::asin(std::max(-1.0f, std::min(1.0f, y))) * to_units));
    }

    std::string SnowboardSky::BackgroundMaterial(const std::string& material, const std::string& resource_group){
        const std::string name = material + SKY_SUFFIX;
        Ogre::MaterialManager& materials = Ogre::MaterialManager::getSingleton();
        if (!materials.resourceExists(name, resource_group)){
            Ogre::MaterialPtr original = materials.getByName(material, resource_group);
            if (!original) return "";
            Ogre::MaterialPtr copy = original->clone(name);
            copy->setDepthCheckEnabled(false);
            copy->setDepthWriteEnabled(false);
            copy->setCullingMode(Ogre::CULL_NONE);
            created_materials_.push_back(name);
        }
        return name;
    }

    void SnowboardSky::Create(const Settings& settings, const std::string& resource_group){
        Destroy();
        settings_ = settings;
        resource_group_ = resource_group;
        colour_material_ = BackgroundMaterial(COLOUR_MATERIAL, resource_group);
        fade_material_ = "";
        {
            const std::string name = std::string(COLOUR_MATERIAL) + "/fade";
            Ogre::MaterialManager& materials = Ogre::MaterialManager::getSingleton();
            if (!materials.resourceExists(name, resource_group)){
                Ogre::MaterialPtr original = materials.getByName(COLOUR_MATERIAL, resource_group);
                if (original){
                    Ogre::MaterialPtr copy = original->clone(name);
                    copy->setDepthCheckEnabled(false);
                    copy->setDepthWriteEnabled(false);
                    copy->setCullingMode(Ogre::CULL_NONE);
                    copy->setSceneBlending(Ogre::SBT_TRANSPARENT_ALPHA);
                    created_materials_.push_back(name);
                    fade_material_ = name;
                }
            }
            else fade_material_ = name;
        }
        panorama_materials_.clear();
        for (const std::string& texture : settings.panorama)
            panorama_materials_.push_back(BackgroundMaterial(MATERIAL_PREFIX + texture, resource_group));
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        node_ = scene->getRootSceneNode()->createChildSceneNode("SnowboardSky");
        bands_ = scene->createManualObject("SnowboardSkyBands");
        panorama_ = scene->createManualObject("SnowboardSkyPanorama");
        fade_ = scene->createManualObject("SnowboardSkyFade");
        // The bands behind the panorama, and both behind the course.
        bands_->setRenderQueueGroup(Ogre::RENDER_QUEUE_BACKGROUND);
        panorama_->setRenderQueueGroup(Ogre::RENDER_QUEUE_SKIES_EARLY);
        // The fade of the end is over everything but the interface.
        fade_->setRenderQueueGroup(Ogre::RENDER_QUEUE_9);
        for (Ogre::ManualObject* object : {bands_, panorama_, fade_}){
            object->setUseIdentityProjection(true);
            object->setUseIdentityView(true);
            object->setDynamic(true);
            node_->attachObject(object);
        }
        Ogre::Viewport* viewport = CameraManager::getSingleton().getViewport();
        viewport_colour_ = viewport->getBackgroundColour();
        viewport->setBackgroundColour(settings.clear);
    }

    void SnowboardSky::Destroy(){
        if (node_ == nullptr) return;
        Ogre::SceneManager* scene = Ogre::Root::getSingleton().getSceneManager("Scene");
        scene->destroyManualObject(bands_);
        scene->destroyManualObject(panorama_);
        scene->destroyManualObject(fade_);
        fade_ = nullptr;
        scene->destroySceneNode(node_);
        bands_ = nullptr;
        panorama_ = nullptr;
        node_ = nullptr;
        // The materials are in the group of the course, not in the default one.
        for (const std::string& name : created_materials_)
            Ogre::MaterialManager::getSingleton().remove(name, resource_group_);
        created_materials_.clear();
        CameraManager::getSingleton().getViewport()->setBackgroundColour(viewport_colour_);
    }

    void SnowboardSky::SetFade(const Ogre::ColourValue& colour){
        if (node_ == nullptr || fade_ == nullptr) return;
        fade_->clear();
        if (colour.a <= 0 || fade_material_.empty()) return;
        fade_->begin(fade_material_, Ogre::RenderOperation::OT_TRIANGLE_LIST, resource_group_);
        const float corners[4][2] = {{-1, 1}, {1, 1}, {1, -1}, {-1, -1}};
        for (const auto& corner : corners){
            fade_->position(corner[0], corner[1], 0);
            fade_->colour(colour);
        }
        fade_->quad(0, 3, 2, 1);
        fade_->end();
        fade_->setBoundingBox(Ogre::AxisAlignedBox::BOX_INFINITE);
    }

    void SnowboardSky::Update(const Ogre::Vector3& direction){
        if (node_ == nullptr) return;
        int yaw = 0, pitch = 0;
        Angles(direction, yaw, pitch);
        bands_->clear();
        panorama_->clear();
        // Pixels of the screen of the game to the coordinates of the viewport, which is 4:3.
        auto corner = [](const float x, const float y){
            return Ogre::Vector3(x / HALF_WIDTH, -y / HALF_HEIGHT, 0);
        };
        for (const Quad& quad : Layout(settings_, yaw, pitch)){
            if (quad.texture < 0){
                if (colour_material_.empty()) continue;
                bands_->begin(colour_material_, Ogre::RenderOperation::OT_TRIANGLE_LIST, resource_group_);
                bands_->position(corner(quad.left, quad.top));
                bands_->colour(quad.top_colour);
                bands_->position(corner(quad.right, quad.top));
                bands_->colour(quad.top_colour);
                bands_->position(corner(quad.right, quad.bottom));
                bands_->colour(quad.bottom_colour);
                bands_->position(corner(quad.left, quad.bottom));
                bands_->colour(quad.bottom_colour);
                bands_->quad(0, 3, 2, 1);
                bands_->end();
                continue;
            }
            if (quad.texture >= static_cast<int>(panorama_materials_.size()) || panorama_materials_[quad.texture].empty())
                continue;
            panorama_->begin(
              panorama_materials_[quad.texture], Ogre::RenderOperation::OT_TRIANGLE_LIST, resource_group_
            );
            panorama_->position(corner(quad.left, quad.top));
            // The material tracks vertex colours (Android), and the panorama has no tint.
            panorama_->colour(Ogre::ColourValue::White);
            panorama_->textureCoord(quad.u_left, 0);
            panorama_->position(corner(quad.right, quad.top));
            // The material tracks vertex colours (Android), and the panorama has no tint.
            panorama_->colour(Ogre::ColourValue::White);
            panorama_->textureCoord(quad.u_right, 0);
            panorama_->position(corner(quad.right, quad.bottom));
            // The material tracks vertex colours (Android), and the panorama has no tint.
            panorama_->colour(Ogre::ColourValue::White);
            panorama_->textureCoord(quad.u_right, 1);
            panorama_->position(corner(quad.left, quad.bottom));
            // The material tracks vertex colours (Android), and the panorama has no tint.
            panorama_->colour(Ogre::ColourValue::White);
            panorama_->textureCoord(quad.u_left, 1);
            panorama_->quad(0, 3, 2, 1);
            panorama_->end();
        }
        // They are on the screen wherever the camera is; their boxes are made again with their parts.
        bands_->setBoundingBox(Ogre::AxisAlignedBox::BOX_INFINITE);
        panorama_->setBoundingBox(Ogre::AxisAlignedBox::BOX_INFINITE);
    }
}
