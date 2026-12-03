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

#include "engine/config/ConfigVar.h"
#include "engine/graphics/DebugDraw.h"
#include "common/Logger.h"
#include "engine/entity/Walkmesh.h"
#include "formats/field/WalkmeshFile.h"

ConfigVar cv_debug_walkmesh(
  "debug_walkmesh",
  "Walkmesh overlay. 0 - Off, 1 - Edges and triangles, 2 - Also the numbers of the triangles.", "0"
);

Walkmesh::Walkmesh(){}

Walkmesh::~Walkmesh(){}


namespace{

    /**
     * Fills a triangle with lines parallel to one of its sides, which looks like a translucent
     * area (the debug drawing has no filled 3D triangles).
     */
    void HatchTriangle(
      const Ogre::Vector3& a, const Ogre::Vector3& b, const Ogre::Vector3& c, const int lines
    ){
        for (int i = 1; i <= lines; ++ i){
            const float t = static_cast<float>(i) / (lines + 1);
            DEBUG_DRAW.Line3d(a + (c - a) * t, b + (c - b) * t);
        }
    }

}

void Walkmesh::UpdateDebug(const int player_triangle, const Ogre::Vector3& player_position){
    const int level = cv_debug_walkmesh.GetI();
    if (level <= 0) return;
    const Ogre::ColourValue blocked(1.0f, 0.0f, 0.0f, 0.8f);
    const Ogre::ColourValue connected(1.0f, 1.0f, 1.0f, 0.45f);
    const Ogre::ColourValue locked(1.0f, 0.6f, 0.1f, 0.8f);
    const Ogre::ColourValue player(0.2f, 1.0f, 0.2f, 0.8f);
    // Numbers are only written for the triangles near the player: the walkmesh can have hundreds.
    const float label_distance = 8.0f;

    DEBUG_DRAW.SetScreenSpace(true);
    DEBUG_DRAW.SetTextAlignment(DEBUG_DRAW.CENTER);
    DEBUG_DRAW.SetFadeDistance(40, 50);
    for (size_t index = 0; index < triangles_.size(); ++ index){
        const WalkmeshTriangle& triangle = triangles_[index];
        const Ogre::Vector3* points[3][2] = {
          {&triangle.a, &triangle.b}, {&triangle.b, &triangle.c}, {&triangle.c, &triangle.a}
        };
        for (int side = 0; side < 3; ++ side){
            const int next = triangle.access_side[side];
            const bool next_exists = next >= 0 && static_cast<size_t>(next) < triangles_.size();
            // A side shared by two triangles is drawn once. The player can't walk into a locked
            // triangle, so its sides are borders for the neighbours.
            const bool is_blocked = !next_exists || triangles_[next].locked;
            if (!is_blocked && static_cast<size_t>(next) < index) continue;
            DEBUG_DRAW.SetColour(is_blocked ? blocked : connected);
            DEBUG_DRAW.Line3d(*points[side][0], *points[side][1]);
        }
        if (static_cast<int>(index) == player_triangle){
            DEBUG_DRAW.SetColour(player);
            HatchTriangle(triangle.a, triangle.b, triangle.c, 8);
        }
        else if (triangle.locked){
            DEBUG_DRAW.SetColour(locked);
            HatchTriangle(triangle.a, triangle.b, triangle.c, 4);
        }
        if (level >= 2 && player_triangle >= 0){
            const Ogre::Vector3 center = (triangle.a + triangle.b + triangle.c) / 3;
            if (center.distance(player_position) <= label_distance){
                DEBUG_DRAW.SetColour(Ogre::ColourValue::White);
                DEBUG_DRAW.Text(center, 0, 0, std::to_string(index));
            }
        }
    }
}

void Walkmesh::Clear(){triangles_.clear();}

void Walkmesh::AddTriangle(const WalkmeshTriangle& triangle){triangles_.push_back(triangle);}

int Walkmesh::GetAccessSide(unsigned int triangle_id, unsigned char side) const{
    if (triangle_id >= triangles_.size()){
        LOG_ERROR("Triangle_id greater than number of triangles in walkmesh or less than zero.");
        return -1;
    }
    if (side >= 3){
        LOG_ERROR("Side greater than 2. Side indexed from 0 to 2.");
        return -1;
    }
    return triangles_[triangle_id].access_side[side];
}

const Ogre::Vector3& Walkmesh::GetA(unsigned int triangle_id) const{
    if (triangle_id >= triangles_.size()){
        LOG_ERROR("Triangle_id greater than number of triangles in walkmesh or less than zero.");
        return Ogre::Vector3::ZERO;
    }
    return triangles_[triangle_id].a;
}

const Ogre::Vector3& Walkmesh::GetB(unsigned int triangle_id) const{
    if (triangle_id >= triangles_.size()){
        LOG_ERROR("Triangle_id greater than number of triangles in walkmesh or less than zero.");
        return Ogre::Vector3::ZERO;
    }
    return triangles_[triangle_id].b;
}

const Ogre::Vector3& Walkmesh::GetC(unsigned int triangle_id) const{
    if (triangle_id >= triangles_.size()){
        LOG_ERROR("Triangle_id greater than number of triangles in walkmesh or less than zero.");
        return Ogre::Vector3::ZERO;
    }
    return triangles_[triangle_id].c;
}

int Walkmesh::GetNumberOfTriangles() const{return triangles_.size();}

void Walkmesh::LockWalkmesh(unsigned int triangle_id, bool lock){
    if (triangle_id >= triangles_.size()){
        LOG_ERROR("Triangle_id greater than number of triangles in walkmesh or less than zero.");
        return;
    }
    triangles_[triangle_id].locked = lock;
}

bool Walkmesh::IsLocked(unsigned int triangle_id) const{
    if (triangle_id >= triangles_.size()){
        LOG_ERROR("Triangle_id greater than number of triangles in walkmesh or less than zero.");
        return false;
    }
    return triangles_[triangle_id].locked;
}

void Walkmesh::load(const VGears::WalkmeshFilePtr &walkmesh){
    for (const auto &triangle : walkmesh->GetTriangles()) AddTriangle(triangle);
}
