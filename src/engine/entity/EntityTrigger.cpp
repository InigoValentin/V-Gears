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

#include "engine/graphics/DebugDraw.h"
#include "engine/entity/Entity.h"
#include "engine/entity/EntityTrigger.h"
#include <algorithm>
#include <OgreStringConverter.h>
#include "engine/config/ConfigVar.h"
#include "engine/script/ScriptManager.h"
#include "engine/Timer.h"

ConfigVar cv_debug_trigger(
  "debug_trigger",
  "Triggers overlay. 0 - Off, 1 - Triggers and entity points, 2 - Also reach and details.", "0"
);

int EntityTrigger::NEAR_EVENT_COOLDOWN_FRAMES = 5;

EntityTrigger::EntityTrigger(const Ogre::String& name):
  name_(name),
  enabled_(false),
  point_1_(Ogre::Vector3::ZERO),
  point_2_(Ogre::Vector3::ZERO),
  approached_(false),
  crossed_(false),
  near_single_event_triggered_(false),
  near_event_cooldown_(0)
{}

EntityTrigger::~EntityTrigger(){}

int EntityTrigger::GetDebugLevel(){return cv_debug_trigger.GetI();}

void EntityTrigger::RecordEvent(const Ogre::String& event){
    last_event_ = event;
    last_event_time_ = Timer::getSingleton().GetSystemTimeTotal();
}

namespace{

    /// Half of the thickness of the lines of the triggers, in the units of the engine.
    const float HALF_THICKNESS = 0.04f;

    /**
     * Draws a line that looks thick: the line and four more around it (above, below and to both
     * sides). The debug lines are always one pixel wide.
     */
    void ThickLine(const Ogre::Vector3& a, const Ogre::Vector3& b){
        Ogre::Vector3 side(-(b.y - a.y), b.x - a.x, 0);
        side = (side.length() > 0.0001f) ? side.normalisedCopy() * HALF_THICKNESS
          : Ogre::Vector3(HALF_THICKNESS, 0, 0);
        const Ogre::Vector3 up(0, 0, HALF_THICKNESS);
        DEBUG_DRAW.Line3d(a, b);
        DEBUG_DRAW.Line3d(a + up, b + up);
        DEBUG_DRAW.Line3d(a - up, b - up);
        DEBUG_DRAW.Line3d(a + side, b + side);
        DEBUG_DRAW.Line3d(a - side, b - side);
    }

}

void EntityTrigger::UpdateDebug(const Ogre::Vector3* player_position, const float reach){
    const int level = GetDebugLevel();
    if (level <= 0) return;
    const float now = Timer::getSingleton().GetSystemTimeTotal();
    const float since_event = now - last_event_time_;
    const bool fired = since_event < 1.0f;

    Ogre::ColourValue colour(0.1f, 0.55f, 1.0f, 0.8f);
    if (!enabled_) colour = Ogre::ColourValue(0.5f, 0.5f, 0.5f, 0.6f);
    else if (fired) colour = Ogre::ColourValue(1.0f, 0.9f, 0.2f, 1.0f);
    else if (approached_) colour = Ogre::ColourValue(0.1f, 0.95f, 0.5f, 0.8f);
    DEBUG_DRAW.SetColour(colour);
    ThickLine(point_1_, point_2_);

    // The zone in which the player activates it: lines at the reach, on both sides.
    if (level >= 2 && enabled_ && player_position != nullptr){
        Ogre::Vector3 side(-(point_2_.y - point_1_.y), point_2_.x - point_1_.x, 0);
        if (side.length() > 0.0001f){
            side = side.normalisedCopy() * reach;
            colour.a = 0.3f;
            DEBUG_DRAW.SetColour(colour);
            DEBUG_DRAW.Line3d(point_1_ + side, point_2_ + side);
            DEBUG_DRAW.Line3d(point_1_ - side, point_2_ - side);
        }
    }

    // The names are written only for the triggers near the player, to keep the text short.
    const Ogre::Vector3 center = (point_1_ + point_2_) / 2;
    if (player_position != nullptr){
        const float label_distance = 15.0f;
        const float nearest = std::min(
          center.distance(*player_position),
          std::min(point_1_.distance(*player_position), point_2_.distance(*player_position))
        );
        if (nearest > label_distance) return;
    }
    DEBUG_DRAW.SetScreenSpace(true);
    DEBUG_DRAW.SetTextAlignment(DEBUG_DRAW.CENTER);
    DEBUG_DRAW.SetFadeDistance(30, 40);
    DEBUG_DRAW.SetColour(Ogre::ColourValue::White);
    DEBUG_DRAW.Text(center, 0, 0, name_);
    if (level < 2) return;

    // Details: state, events of its script and the last event.
    if (!debug_events_found_){
        debug_events_found_ = true;
        const char* events[] = {"on_approach", "on_cross", "on_near", "on_near_once", "on_leave", "on_interact"};
        for (const char* event : events){
            if (ScriptManager::getSingleton().EntityHasFunction(name_, event))
                debug_events_ += (debug_events_.empty() ? "" : ", ") + Ogre::String(event);
        }
        if (debug_events_.empty()) debug_events_ = "no events";
    }
    Ogre::String state = enabled_ ? "idle" : "disabled";
    if (enabled_ && (approached_ || crossed_ || near_single_event_triggered_)){
        state = "";
        if (approached_) state += "approached ";
        if (crossed_) state += "crossed ";
        if (near_single_event_triggered_) state += "near_once ";
    }
    DEBUG_DRAW.Text(center, 0, 12, state);
    DEBUG_DRAW.Text(center, 0, 24, debug_events_);
    if (!last_event_.empty()){
        DEBUG_DRAW.Text(
          center, 0, 36, "last: " + last_event_ + " " + Ogre::StringConverter::toString(since_event, 1) + "s"
        );
    }
}

const Ogre::String& EntityTrigger::GetName() const{return name_;}

void EntityTrigger::SetEnabled(const bool enabled){
    enabled_ = enabled;
    if (enabled == false) Clear();
}

bool EntityTrigger::IsEnabled() const{return enabled_;}

void EntityTrigger::SetPoints(
  const Ogre::Vector3& point1, const Ogre::Vector3& point2
){
    point_1_ = point1;
    point_2_ = point2;
}

const Ogre::Vector3& EntityTrigger::GetPoint1() const{return point_1_;}

const Ogre::Vector3& EntityTrigger::GetPoint2() const{return point_2_;}

const bool EntityTrigger::CheckApproached(){return approached_;}

void EntityTrigger::SetApproached(const bool approached){approached_ = approached;}

const bool EntityTrigger::CheckCrossed(){return crossed_;}

void EntityTrigger::SetCrossed(const bool crossed){crossed_ = crossed;}

const bool EntityTrigger::CheckNearSingleEventTriggered(){return near_single_event_triggered_;}

void EntityTrigger::SetNearSingleEventTriggered(const bool triggered){
    near_single_event_triggered_ = triggered;
}

const int EntityTrigger::GetNearEventCooldown(){return near_event_cooldown_;}

void EntityTrigger::DecreaseNearEventCooldown(){
    if (near_event_cooldown_ > 0) near_event_cooldown_ --;
}

void EntityTrigger::ResetNearEventCooldown(){near_event_cooldown_ = NEAR_EVENT_COOLDOWN_FRAMES;}

void EntityTrigger::Clear(){
    approached_ = false;
    crossed_ = false;
    near_single_event_triggered_ = false;
    near_event_cooldown_ = 0;
}

