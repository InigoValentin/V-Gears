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
#include <OgreEntity.h>
#include <OgreManualObject.h>
#include <OgreMaterialManager.h>
#include <OgreRoot.h>
#include <OgreSceneManager.h>
#include <OgreSubEntity.h>
#include <OgreTechnique.h>
#include "common/Logger.h"
#include "modules/minigame/HighwayScenery.h"

namespace VGears{

    const float HighwayScenery::SCALE = 0.05f;

    namespace{

        /** Units of road of each of the objects the road is made of. */
        const int CHUNK = 8;
        /** Units of road still drawn behind the first one that is seen. */
        const int BEHIND = 6;
        const char* const PIECE_PREFIX = "highway_piece_";
        const char* const ROAD_PREFIX = "highway_road_";
        /** The order the layers of the background are drawn in: sky, clouds, skyline and pillars. */
        const int LAYER_ORDER[] = {2, 1, 3, 0};

        /**
         * From the axes of the game (y down, z forward) to those of the scene (y up, z backward), which are the
         * ones the converted models have. It is its own inverse.
         */
        const Ogre::Matrix3 AXES(1, 0, 0, 0, -1, 0, 0, 0, -1);

        Ogre::Quaternion ToSceneRotation(const Ogre::Matrix3& rotation){
            return Ogre::Quaternion(AXES * rotation * AXES);
        }

        Ogre::SceneManager* Scene(){return Ogre::Root::getSingleton().getSceneManager("Scene");}
    }

    void HighwayScenery::Clear(){
        road_.Clear();
        piece_names_.clear();
        asphalt_.clear();
        barriers_.clear();
        pieces_.clear();
        switches_.clear();
        background_pieces_.fill(0);
        piece_scale_ = 1;
        background_scale_ = 1;
        background_drop_ = 0;
        has_road_ = false;
    }

    void HighwayScenery::SetBackground(const int layer, const int piece){
        if (layer >= 0 && layer < LAYERS) background_pieces_[layer] = piece;
    }

    void HighwayScenery::SetScales(const float piece, const float background, const float drop){
        piece_scale_ = piece;
        background_scale_ = background;
        background_drop_ = drop;
    }

    void HighwayScenery::Create(
      Ogre::SceneNode* root, const std::string& group, const Settings& settings, const int units,
      const float middle
    ){
        Destroy();
        settings_ = settings;
        group_ = group;
        middle_ = middle;
        road_.Build(settings.segment_length, units + settings.road_drawn);
        const std::vector<HighwayRoad::Segment>& segments = road_.GetSegments();
        last_unit_ = static_cast<int>(segments.size()) - 1;
        for (size_t i = 0; i < segments.size(); ++ i){
            if (segments[i].surface != settings.road_end_tile) continue;
            last_unit_ = static_cast<int>(i);
            break;
        }
        node_ = root->createChildSceneNode();
        CreateRoad(group);
        PlacePieces();
        CreateBackground();
        Update(0);
    }

    void HighwayScenery::Destroy(){
        if (node_ == nullptr) return;
        for (Placed& placed : placed_) Show(placed, false);
        for (Placed& layer : background_) Show(layer, false);
        for (Ogre::ManualObject* chunk : chunks_) Scene()->destroyManualObject(chunk);
        chunks_.clear();
        placed_.clear();
        first_of_unit_.clear();
        shown_first_ = shown_end_ = 0;
        background_.fill(Placed());
        node_->removeAndDestroyAllChildren();
        Scene()->destroySceneNode(node_);
        node_ = nullptr;
    }

    std::string HighwayScenery::RoadMaterial(const std::string& texture, const std::string& group) const{
        const std::string name = ROAD_PREFIX + texture;
        Ogre::MaterialManager& manager = Ogre::MaterialManager::getSingleton();
        if (!manager.resourceExists(name, group)){
            Ogre::MaterialPtr material = manager.create(name, group);
            Ogre::Pass* pass = material->getTechnique(0)->getPass(0);
            pass->setLightingEnabled(false);
            pass->setCullingMode(Ogre::CULL_NONE);
            Ogre::TextureUnitState* unit = pass->createTextureUnitState(name + ".png");
            unit->setTextureFiltering(Ogre::TFO_BILINEAR);
            unit->setTextureAddressingMode(Ogre::TextureUnitState::TAM_CLAMP);
        }
        return name;
    }

    void HighwayScenery::CreateRoad(const std::string& group){
        const std::vector<HighwayRoad::Segment>& segments = road_.GetSegments();
        /** The corners of a unit of road: the edges of the asphalt and the tops of the barriers. */
        auto corners = [this](const HighwayRoad::Segment& segment){
            const float wall = segment.width / 2.0f;
            const float edge = wall - settings_.road_edge;
            const float height = static_cast<float>(settings_.barrier_height);
            const Ogre::Matrix3 rotation = HighwayRoad::Rotation(segment.pitch, segment.heading, segment.bank);
            std::array<Ogre::Vector3, 4> result = {
              Ogre::Vector3(-edge, 0, 0), Ogre::Vector3(edge, 0, 0),
              Ogre::Vector3(-wall, height, 0), Ogre::Vector3(wall, height, 0)
            };
            for (Ogre::Vector3& corner : result) corner = AXES * (segment.position + rotation * corner) * SCALE;
            return result;
        };
        for (int start = 1; start <= last_unit_; start += CHUNK){
            // The faces of the chunk, by their material: four corners and their places on the texture.
            std::map<std::string, std::vector<std::array<Ogre::Vector3, 4>>> faces;
            for (int unit = start; unit < start + CHUNK && unit <= last_unit_; ++ unit){
                const auto last = corners(segments[unit - 1]);
                const auto next = corners(segments[unit]);
                const int surface = segments[unit].surface;
                if (surface >= 0 && surface < static_cast<int>(asphalt_.size()))
                    faces[asphalt_[surface]].push_back({last[1], next[1], last[0], next[0]});
                std::vector<std::array<Ogre::Vector3, 4>>& barrier = faces[barriers_[unit % barriers_.size()]];
                barrier.push_back({last[2], last[0], next[2], next[0]});
                barrier.push_back({last[3], last[1], next[3], next[1]});
            }
            if (faces.empty()) continue;
            Ogre::ManualObject* object = Scene()->createManualObject();
            for (const auto& material : faces){
                object->begin(RoadMaterial(material.first, group), Ogre::RenderOperation::OT_TRIANGLE_LIST, group);
                unsigned int first = 0;
                for (const auto& face : material.second){
                    const Ogre::Vector2 places[] = {{0, 0}, {0, 1}, {1, 0}, {1, 1}};
                    for (int i = 0; i < 4; ++ i){
                        object->position(face[i]);
                        object->textureCoord(places[i]);
                    }
                    object->triangle(first, first + 1, first + 2);
                    object->triangle(first + 2, first + 1, first + 3);
                    first += 4;
                }
                object->end();
            }
            object->setVisible(false);
            node_->attachObject(object);
            chunks_.push_back(object);
        }
    }

    void HighwayScenery::PlacePieces(){
        const std::vector<HighwayRoad::Segment>& segments = road_.GetSegments();
        // The height each list keeps for the pieces that don't follow the road up and down.
        std::map<int, float> kept;
        std::map<std::string, bool> found;
        for (const Piece& piece : pieces_){
            if (piece.unit < 0 || piece.unit > last_unit_) continue;
            const HighwayRoad::Segment& segment = segments[piece.unit];
            Ogre::Vector3 position = road_.Place(
              static_cast<float>(piece.unit) * settings_.segment_length, Ogre::Vector3(piece.x, 0, 0)
            );
            if (piece.piece == 0){
                if ((piece.flags & 2) != 0) kept[piece.stream] = position.y;
                continue;
            }
            position.y = ((piece.flags & 1) != 0 ? kept[piece.stream] : position.y) - piece.height;
            const auto name = piece_names_.find(piece.piece);
            if (name == piece_names_.end()) continue;
            Placed placed;
            placed.unit = piece.unit;
            placed.mesh = PIECE_PREFIX + name->second + ".mesh";
            if (found.count(placed.mesh) == 0){
                found[placed.mesh] = Ogre::ResourceGroupManager::getSingleton().resourceExists(group_, placed.mesh);
                if (!found[placed.mesh]) LOG_WARNING("The motorbike chase has no " + placed.mesh);
            }
            if (!found[placed.mesh]) continue;
            placed.position = AXES * position * SCALE;
            // The first six lists stand upright, the others bank and slope with the road.
            placed.orientation = ToSceneRotation(HighwayRoad::Rotation(segment, piece.yaw, piece.stream < 6));
            placed_.push_back(placed);
        }
        std::stable_sort(
          placed_.begin(), placed_.end(), [](const Placed& a, const Placed& b){return a.unit < b.unit;}
        );
        first_of_unit_.assign(last_unit_ + 2, placed_.size());
        for (size_t i = placed_.size(); i -- > 0;) first_of_unit_[placed_[i].unit] = i;
        for (size_t unit = first_of_unit_.size() - 1; unit -- > 0;)
            first_of_unit_[unit] = std::min(first_of_unit_[unit], first_of_unit_[unit + 1]);
    }

    void HighwayScenery::Show(Placed& placed, const bool visible){
        if (visible == (placed.entity != nullptr)) return;
        if (visible){
            placed.entity = Scene()->createEntity(placed.mesh);
            placed.node = node_->createChildSceneNode(placed.position, placed.orientation);
            placed.node->setScale(Ogre::Vector3(SCALE * piece_scale_));
            placed.node->attachObject(placed.entity);
            return;
        }
        placed.node->detachAllObjects();
        Scene()->destroyEntity(placed.entity);
        Scene()->destroySceneNode(placed.node);
        placed.entity = nullptr;
        placed.node = nullptr;
    }

    void HighwayScenery::CreateBackground(){
        for (int layer = 0; layer < LAYERS; ++ layer){
            const auto name = piece_names_.find(background_pieces_[layer]);
            if (name == piece_names_.end()) continue;
            const std::string mesh = PIECE_PREFIX + name->second + ".mesh";
            if (!Ogre::ResourceGroupManager::getSingleton().resourceExists(group_, mesh)) continue;
            Placed& placed = background_[layer];
            placed.mesh = mesh;
            placed.orientation = Ogre::Quaternion::IDENTITY;
            Show(placed, true);
            placed.node->setScale(Ogre::Vector3(SCALE * background_scale_));
            // Behind everything, in their own order.
            placed.entity->setRenderQueueGroup(Ogre::RENDER_QUEUE_SKIES_EARLY + LAYER_ORDER[layer]);
            for (unsigned int i = 0; i < placed.entity->getNumSubEntities(); ++ i){
                const Ogre::MaterialPtr material = placed.entity->getSubEntity(i)->getMaterial();
                if (!material) continue;
                material->setDepthWriteEnabled(false);
                material->setCullingMode(Ogre::CULL_NONE);
            }
        }
    }

    void HighwayScenery::Update(const float travelled){
        if (node_ == nullptr) return;
        riders_ = travelled + settings_.rider_ahead;
        view_position_ = road_.Place(riders_ + middle_, Ogre::Vector3::ZERO);
        view_inverse_ = road_.Direction(riders_ + middle_).Transpose();

        const Ogre::Quaternion turn = ToSceneRotation(view_inverse_);
        node_->setOrientation(turn);
        node_->setPosition(-(turn * (AXES * view_position_ * SCALE)));

        const int gone = static_cast<int>(travelled / std::max(1, settings_.segment_length));
        const int first = std::max(0, gone - BEHIND);
        const int end = std::min(last_unit_ + 1, gone + settings_.road_drawn);
        for (size_t i = 0; i < chunks_.size(); ++ i){
            const int start = 1 + static_cast<int>(i) * CHUNK;
            chunks_[i]->setVisible(start < end && start + CHUNK > first);
        }
        const size_t from = first_of_unit_[std::min(first, last_unit_ + 1)];
        const size_t to = std::max(from, first_of_unit_[std::max(0, end)]);
        for (size_t i = shown_first_; i < shown_end_; ++ i)
            if (i < from || i >= to) Show(placed_[i], false);
        for (size_t i = from; i < to; ++ i) Show(placed_[i], true);
        shown_first_ = from;
        shown_end_ = to;

        std::array<bool, LAYERS> on{};
        for (const Switch& change : switches_)
            if (change.time <= gone && change.layer >= 0 && change.layer < LAYERS) on[change.layer] = change.on;
        // The background goes with the view, a way under it, and keeps still while the road turns.
        const Ogre::Vector3 centre = AXES * view_position_ * SCALE - Ogre::Vector3(0, background_drop_ * SCALE, 0);
        for (int layer = 0; layer < LAYERS; ++ layer){
            if (background_[layer].node == nullptr) continue;
            background_[layer].node->setPosition(centre);
            background_[layer].node->setVisible(on[layer]);
        }
    }

    Ogre::Vector3 HighwayScenery::ToScene(const float x, const float z, const float height) const{
        const Ogre::Vector3 world = road_.Place(riders_ + z, Ogre::Vector3(x, -height, 0));
        // The origin of the scene is a way ahead of the riders.
        return AXES * (view_inverse_ * (world - view_position_)) * SCALE;
    }

    Ogre::Vector3 HighwayScenery::Up() const{return AXES * (view_inverse_ * Ogre::Vector3(0, -1, 0));}

    Ogre::Quaternion HighwayScenery::Orientation(const float z) const{
        return ToSceneRotation(view_inverse_ * road_.Rotation(riders_ + z));
    }
}
