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
#include "modules/minigame/HighwayRoad.h"

namespace VGears{

    namespace{

        /** A turn, and 1.0 in the fixed point of ff7.exe. */
        const int FULL = 4096;

        float Radians(const int angle){return angle * 6.28318530718f / FULL;}

        Ogre::Matrix3 AroundX(const int angle){
            const float c = std::cos(Radians(angle)), s = std::sin(Radians(angle));
            return Ogre::Matrix3(1, 0, 0, 0, c, -s, 0, s, c);
        }

        Ogre::Matrix3 AroundY(const int angle){
            const float c = std::cos(Radians(angle)), s = std::sin(Radians(angle));
            return Ogre::Matrix3(c, 0, s, 0, 1, 0, -s, 0, c);
        }

        Ogre::Matrix3 AroundZ(const int angle){
            const float c = std::cos(Radians(angle)), s = std::sin(Radians(angle));
            return Ogre::Matrix3(c, -s, 0, s, c, 0, 0, 0, 1);
        }

        /** An angle between two, going the shortest way. */
        int Between(const int from, const int to, const float fraction){
            int difference = (to - from) % FULL;
            if (difference > FULL / 2) difference -= FULL;
            else if (difference < -FULL / 2) difference += FULL;
            return from + static_cast<int>(difference * fraction);
        }
    }

    void HighwayRoad::Clear(){
        stretches_.clear();
        surfaces_.clear();
        segments_.clear();
    }

    int HighwayRoad::TurnStep(const int radius){
        // Half the angle of a chord of one unit of road, whose length is 2048 / 4096 of the unit.
        const long long square = std::max(0LL, static_cast<long long>(radius) * radius * FULL - FULL / 4);
        const int distance = static_cast<int>(std::sqrt(square / static_cast<double>(FULL)) * FULL);
        return static_cast<int>(std::atan2(FULL / 2.0, static_cast<double>(distance)) * FULL / 6.28318530718) * 2;
    }

    Ogre::Matrix3 HighwayRoad::Rotation(const int pitch, const int heading, const int bank){
        return AroundX(pitch) * AroundY(heading) * AroundZ(-bank);
    }

    void HighwayRoad::Build(const int segment_length, const int units){
        segments_.clear();
        segment_length_ = segment_length;
        Ogre::Vector3 position = Ogre::Vector3::ZERO;
        size_t next = 0;
        Stretch stretch;
        // The bank and the slope go from the ones of the last stretch to the ones of this one, in the
        // fixed point of ff7.exe.
        int bank_from = 0, pitch_from = 0;
        int bank_step = 0, pitch_step = 0, bank_sum = 0, pitch_sum = 0;
        int left = 0, heading = 0, turn_step = 0;
        size_t counter = 0;
        for (int unit = 0; unit < units; ++ unit){
            if (left == 0){
                if (next >= stretches_.size() || stretches_[next].length <= 0) break;
                bank_from = stretch.bank;
                pitch_from = stretch.pitch;
                stretch = stretches_[next ++];
                left = stretch.length;
                bank_step = (stretch.bank - bank_from) * 0x10000 / stretch.length;
                pitch_step = (stretch.pitch - pitch_from) * 0x10000 / stretch.length;
                bank_sum = 0;
                pitch_sum = 0;
                turn_step = TurnStep(stretch.radius);
                counter = 0;
            }
            Segment segment;
            if (stretch.surface >= 0 && stretch.surface < static_cast<int>(surfaces_.size())){
                const std::vector<int>& surface = surfaces_[stretch.surface];
                if (!surface.empty()){
                    counter = (counter + 1) % surface.size();
                    segment.surface = surface[counter];
                }
            }
            if (stretch.turn == RIGHT) heading += turn_step;
            else if (stretch.turn == LEFT) heading -= turn_step;
            heading %= FULL;
            -- left;
            bank_sum += bank_step;
            pitch_sum += pitch_step;
            segment.bank = bank_from + (bank_sum >> 16);
            segment.pitch = pitch_from + (pitch_sum >> 16);
            segment.heading = heading;
            segment.width = stretch.width;
            // The step along the road takes the heading first, unlike the sides of the unit.
            position += AroundY(segment.heading) * AroundX(segment.pitch)
              * Ogre::Vector3(0, 0, static_cast<float>(segment_length));
            segment.position = position;
            segments_.push_back(segment);
        }
    }

    float HighwayRoad::Find(const float distance, size_t& first, size_t& second) const{
        const float units = std::max(0.0f, distance / std::max(1, segment_length_));
        const size_t last = segments_.size() - 1;
        first = std::min(static_cast<size_t>(units), last);
        second = std::min(first + 1, last);
        return first == last ? 0.0f : units - static_cast<float>(first);
    }

    Ogre::Vector3 HighwayRoad::Place(const float distance, const Ogre::Vector3& offset) const{
        if (segments_.empty()) return Ogre::Vector3::ZERO;
        size_t first, second;
        const float fraction = Find(distance, first, second);
        const Segment& a = segments_[first];
        const Segment& b = segments_[second];
        const Ogre::Vector3 from = a.position + Rotation(a.pitch, a.heading, a.bank) * offset;
        const Ogre::Vector3 to = b.position + Rotation(b.pitch, b.heading, b.bank) * offset;
        return from + (to - from) * fraction;
    }

    Ogre::Matrix3 HighwayRoad::Rotation(const float distance) const{
        if (segments_.empty()) return Ogre::Matrix3::IDENTITY;
        size_t first, second;
        const float fraction = Find(distance, first, second);
        const Segment& a = segments_[first];
        const Segment& b = segments_[second];
        return Rotation(
          Between(a.pitch, b.pitch, fraction), Between(a.heading, b.heading, fraction),
          Between(a.bank, b.bank, fraction)
        );
    }

    Ogre::Matrix3 HighwayRoad::Direction(const float distance) const{
        if (segments_.empty()) return Ogre::Matrix3::IDENTITY;
        size_t first, second;
        const float fraction = Find(distance, first, second);
        const Segment& a = segments_[first];
        const Segment& b = segments_[second];
        return AroundY(Between(a.heading, b.heading, fraction)) * AroundX(Between(a.pitch, b.pitch, fraction));
    }

    Ogre::Matrix3 HighwayRoad::Rotation(const Segment& segment, const int yaw, const bool upright){
        if (upright) return AroundY(segment.heading + yaw);
        return Rotation(segment.pitch, segment.heading + yaw, segment.bank);
    }
}
