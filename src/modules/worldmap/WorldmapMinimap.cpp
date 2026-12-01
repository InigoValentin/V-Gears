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

#include "modules/worldmap/WorldmapMinimap.h"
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

    /// The map image of the game (midlmap) is 216 x 168 pixels, 6 for each mesh, in a 256 x 256 texture.
    static const float IMAGE_U = 216.0f / 256.0f;
    static const float IMAGE_V = 168.0f / 256.0f;
    static const float IMAGE_ASPECT = 216.0f / 168.0f;

    /// Material of something drawn over the screen.
    static MaterialPtr ScreenMaterial(const std::string& name, const std::string& texture, const float alpha){
        MaterialPtr material = MaterialManager::getSingleton().getByName(name);
        if (!material.isNull()) return material;
        material = MaterialManager::getSingleton().create(name, ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
        Pass* pass = material->getTechnique(0)->getPass(0);
        pass->setLightingEnabled(false);
        pass->setFog(true);
        pass->setDepthWriteEnabled(false);
        pass->setDepthCheckEnabled(false);
        pass->setCullingMode(CULL_NONE);
        pass->setSceneBlending(SBT_TRANSPARENT_ALPHA);
        if (!texture.empty()){
            TextureUnitState* unit = pass->createTextureUnitState(LoadKeyedWorldMapTexture(texture));
            unit->setTextureFiltering(TFO_NONE);
            unit->setAlphaOperation(LBX_SOURCE1, LBS_MANUAL, LBS_CURRENT, alpha);
        }
        return material;
    }

    /// Creates an object drawn in screen coordinates (-1 to 1 in both axes).
    static ManualObject* CreateScreenObject(const std::string& name, const int priority){
        SceneManager* scene = Root::getSingleton().getSceneManager("Scene");
        ManualObject* object = scene->createManualObject(name);
        object->setUseIdentityProjection(true);
        object->setUseIdentityView(true);
        object->setRenderQueueGroupAndPriority(RENDER_QUEUE_OVERLAY - 1, priority);
        AxisAlignedBox infinite;
        infinite.setInfinite();
        object->setBoundingBox(infinite);
        object->setDynamic(true);
        scene->getRootSceneNode()->createChildSceneNode(name + "Node")->attachObject(object);
        return object;
    }

    void WorldmapMinimap::Toggle(){
        size_ = size_ == Size::SMALL ? Size::BIG : (size_ == Size::BIG ? Size::HIDDEN : Size::SMALL);
    }

    void WorldmapMinimap::Show(const float u, const float v, const float heading, const float aspect){
        if (size_ == Size::HIDDEN){
            Hide();
            return;
        }
        try{
            const bool first = map_ == nullptr;
            if (first){
                map_ = CreateScreenObject("WorldMapMinimap", 1);
                mark_ = CreateScreenObject("WorldMapMinimapMark", 2);
            }
            // Width and height of the map, and its lower left corner, in screen coordinates.
            const float width = size_ == Size::BIG ? 1.4f : 0.56f;
            const float height = width * aspect / IMAGE_ASPECT;
            const float left = size_ == Size::BIG ? -width / 2 : 0.97f - width;
            const float bottom = size_ == Size::BIG ? -height / 2 : -0.96f;

            // The small map, which is over what is being played, can be seen through more than the big one.
            const std::string material = (size_ == Size::BIG
              ? ScreenMaterial("WorldMapMinimap", "midlmap", 0.56f)
              : ScreenMaterial("WorldMapMinimapSmall", "midlmap", 0.28f))->getName();
            if (map_->getNumSections() == 0) map_->begin(material, RenderOperation::OT_TRIANGLE_LIST);
            else map_->beginUpdate(0);
            const Vector2 corners[] = {Vector2(0, 0), Vector2(1, 0), Vector2(1, 1), Vector2(0, 1)};
            for (const Vector2& corner : corners){
                map_->position(left + corner.x * width, bottom + (1.0f - corner.y) * height, 0);
                map_->textureCoord(corner.x * IMAGE_U, corner.y * IMAGE_V);
            }
            map_->quad(0, 3, 2, 1);
            map_->end();
            // The material changes with the size.
            map_->setMaterialName(0, material);

            // A triangle with its point where the player is, which opens where the camera looks: south (+Z)
            // is down.
            const Vector2 forward(std::sin(heading), -std::cos(heading));
            const Vector2 side(-forward.y, forward.x);
            const Vector2 centre(left + u * width, bottom + (1.0f - v) * height);
            const float length = size_ == Size::BIG ? 0.045f : 0.03f;
            const Vector2 points[] = {
                Vector2::ZERO, forward * length * 1.6f + side * length * 0.8f,
                forward * length * 1.6f - side * length * 0.8f
            };
            const std::string mark_material = ScreenMaterial("WorldMapMinimapMark", "", 1.0f)->getName();
            if (mark_->getNumSections() == 0) mark_->begin(mark_material, RenderOperation::OT_TRIANGLE_LIST);
            else mark_->beginUpdate(0);
            for (const Vector2& point : points){
                mark_->position(centre.x + point.x, centre.y + point.y * aspect, 0);
                mark_->colour(1.0f, 0.95f, 0.2f, 0.5f);
            }
            mark_->triangle(0, 1, 2);
            mark_->end();
            map_->setVisible(true);
            mark_->setVisible(true);
        }
        catch (const Ogre::Exception& exception){
            LogManager::getSingleton().logMessage("Can't show the map of the world: " + exception.getDescription());
            size_ = Size::HIDDEN;
        }
    }

    void WorldmapMinimap::Hide(){
        if (map_ != nullptr) map_->setVisible(false);
        if (mark_ != nullptr) mark_->setVisible(false);
    }
} // namespace VGears
