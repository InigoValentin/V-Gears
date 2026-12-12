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
#include "modules/minigame/SnowboardCourse.h"

namespace VGears{

    namespace{

        /** Units of a turn. */
        const float TURN = 4096.0f;
        const int TRIANGLES = (SnowboardCourse::SIDE - 1) * (SnowboardCourse::SIDE - 1) * 2;
    }

    void SnowboardCourse::Clear(){
        blocks_.clear();
        tracks_.clear();
    }

    bool SnowboardCourse::AddBlock(
      const std::array<int, 4>& header, const std::vector<int>& points, const std::vector<int>& colours,
      const std::vector<int>& triangles
    ){
        if (points.size() != POINTS * 3 || colours.size() != POINTS * 3 || triangles.size() != TRIANGLES * 3)
            return false;
        for (const int point : triangles) if (point < 0 || point >= POINTS) return false;
        Block block;
        block.header = header;
        for (size_t i = 0; i < POINTS; ++ i){
            block.points.emplace_back(points[3 * i], points[3 * i + 1], points[3 * i + 2]);
            block.colours.emplace_back(colours[3 * i] / 255.0f, colours[3 * i + 1] / 255.0f, colours[3 * i + 2] / 255.0f);
        }
        block.triangles = triangles;
        blocks_.push_back(block);
        return true;
    }

    bool SnowboardCourse::AddTrack(
      const int previous, const int next_1, const int next_2, const std::vector<int>& blocks,
      const std::vector<int>& positions, const std::vector<int>& yaws, const std::vector<int>& scenery
    ){
        const size_t count = blocks.size();
        if (count == 0 || positions.size() != count * 3 || yaws.size() != count || scenery.size() != count * 4)
            return false;
        Track track;
        track.previous = previous;
        track.next = {next_1, next_2};
        for (size_t i = 0; i < count; ++ i){
            if (blocks[i] < 0 || blocks[i] >= static_cast<int>(blocks_.size())) return false;
            Placement placement;
            placement.block = blocks[i];
            placement.position = Ogre::Vector3(positions[3 * i], positions[3 * i + 1], positions[3 * i + 2]);
            placement.yaw = yaws[i];
            for (size_t s = 0; s < 4; ++ s) placement.scenery[s] = scenery[4 * i + s];
            track.placements.push_back(placement);
        }
        tracks_.push_back(track);
        return true;
    }

    bool SnowboardCourse::SetBlockRide(
      const int block, const std::vector<int>& measures, const std::vector<int>& ground
    ){
        if (block < 0 || block >= static_cast<int>(blocks_.size())) return false;
        if (measures.size() != POINTS || ground.size() != TRIANGLES) return false;
        blocks_[block].measures = measures;
        blocks_[block].ground = ground;
        return true;
    }

    bool SnowboardCourse::SetTrackRide(
      const int track, const std::vector<int>& flags, const bool closed, const std::vector<int>& ahead
    ){
        if (track < 0 || track >= static_cast<int>(tracks_.size())) return false;
        if (flags.size() != tracks_[track].placements.size()) return false;
        if (!ahead.empty() && ahead.size() != flags.size()) return false;
        tracks_[track].flags = flags;
        tracks_[track].closed = closed;
        tracks_[track].ahead = ahead;
        return true;
    }

    bool SnowboardCourse::CanRide() const{
        if (!IsComplete()) return false;
        for (const Block& block : blocks_) if (block.measures.empty()) return false;
        for (const Track& track : tracks_) if (track.flags.size() != track.placements.size()) return false;
        return true;
    }

    bool SnowboardCourse::IsComplete() const{
        if (blocks_.empty() || tracks_.empty()) return false;
        const int count = static_cast<int>(tracks_.size());
        for (const Track& track : tracks_){
            if (track.previous >= count) return false;
            for (const int next : track.next) if (next < 0 || next >= count) return false;
        }
        return true;
    }

    Ogre::Vector3 SnowboardCourse::ToEngine(const Ogre::Vector3& point){return {point.x, -point.y, -point.z};}

    Ogre::Vector3 SnowboardCourse::GetPosition(const int track, const int placement) const{
        return ToEngine(tracks_.at(track).placements.at(placement).position);
    }

    Ogre::Quaternion SnowboardCourse::GetOrientation(const int track, const int placement) const{
        // ff7.exe turns x to x cos + z sin and z to z cos - x sin, which with z turned is the other way around y.
        const float angle = tracks_.at(track).placements.at(placement).yaw * Ogre::Math::TWO_PI / TURN;
        return Ogre::Quaternion(Ogre::Radian(-angle), Ogre::Vector3::UNIT_Y);
    }

    Ogre::Vector3 SnowboardCourse::GetPoint(const int track, const int placement, const int point) const{
        const Placement& place = tracks_.at(track).placements.at(placement);
        const Ogre::Vector3 local = ToEngine(blocks_.at(place.block).points.at(point));
        return GetPosition(track, placement) + GetOrientation(track, placement) * local;
    }

    Ogre::ColourValue SnowboardCourse::GetColour(const int track, const int placement, const int point) const{
        const Track& current = tracks_.at(track);
        if (point < SIDE){
            // The first row takes the colours of the last row of the block before, in this track or in the one
            // before it.
            const Placement* before = nullptr;
            if (placement > 0) before = &current.placements.at(placement - 1);
            else if (current.previous >= 0 && !tracks_.at(current.previous).placements.empty())
                before = &tracks_.at(current.previous).placements.back();
            if (before != nullptr) return blocks_.at(before->block).colours.at(POINTS - SIDE + point);
        }
        return blocks_.at(current.placements.at(placement).block).colours.at(point);
    }
}
