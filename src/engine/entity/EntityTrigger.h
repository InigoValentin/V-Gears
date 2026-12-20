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

#pragma once

#include <OgreRoot.h>

class Entity;

/**
 * An entity trigger.
 */
class EntityTrigger{

    public:

        /**
         * Constructor.
         *
         * @param[in] name The trigger name.
         */
        EntityTrigger(const Ogre::String& name);

        /**
         * Destructor.
         */
        virtual ~EntityTrigger();

        /**
         * Gets the level of the debug overlay of the triggers and the points: 0 is off, 1 draws
         * them, 2 adds the details of each trigger.
         *
         * @return The level.
         */
        static int GetDebugLevel();

        /**
         * Draws the trigger, if the debug variable asks for it.
         *
         * The line is thick and has a colour for its state: grey if it is disabled, blue if it is
         * waiting, green if something is within its reach, and yellow for a second after one of
         * its events was fired. At level 2 it also shows the reach and the details of the trigger.
         *
         * @param[in] player_position Position of the player, nullptr if there is no player. Only
         * the names of the triggers near the player are written.
         * @param[in] reach Distance to the line at which the player activates it.
         */
        void UpdateDebug(const Ogre::Vector3* player_position, const float reach);

        /**
         * Notes that an event of the trigger has been fired, to show it in the debug overlay.
         *
         * @param[in] event Name of the event, for example "on_cross".
         */
        void RecordEvent(const Ogre::String& event);

        /**
         * Retrieves the trigger name.
         *
         * @return The trigger name.
         */
        const Ogre::String& GetName() const;

        /**
         * Enables or disables the trigger.
         *
         * When disabled, all the activators are removed.
         *
         * @param[in] enabled True to enable the trigger, false to disable it.
         */
        void SetEnabled(const bool enabled);

        /**
         * Checks if the trigger is enabled.
         *
         * @return True if it's enabled, false otherwise.
         */
        bool IsEnabled() const;

        /**
         * Sets the slip flag of the line (SLIP): near it, the player barely slides along walls.
         *
         * @param[in] slip True to turn it on.
         */
        void SetSlip(const bool slip){slip_ = slip;}

        /**
         * Checks the slip flag of the line.
         *
         * @return True if it is on.
         */
        bool GetSlip() const{return slip_;}

        /**
         * Makes the line change an area of the background, as the background triggers of the
         * original game (the doors that open when the player is near them).
         *
         * @param[in] area Area of the background.
         * @param[in] state Layer of the area that is turned on or off.
         * @param[in] behavior What the line does, from 0 to 5: 0 turns the layer on when the player
         * is near, 1 turns it off, 2 turns it on near and off away, 3 off near and on away, and 4
         * and 5 are as 2 and 3, but only when the player is away on the minus side of the line.
         */
        void SetBackground(const int area, const int state, const int behavior){
            background_area_ = area;
            background_state_ = state;
            background_behavior_ = behavior;
        }

        /**
         * Checks if the line changes an area of the background.
         *
         * @return True if it does.
         */
        bool HasBackground() const{return background_behavior_ >= 0;}

        /**
         * Retrieves the area of the background the line changes.
         *
         * @return The area.
         */
        int GetBackgroundArea() const{return background_area_;}

        /**
         * Retrieves the layer of the area of the background the line changes.
         *
         * @return The layer.
         */
        int GetBackgroundState() const{return background_state_;}

        /**
         * Retrieves what the line does to the background, as {@see SetBackground}.
         *
         * @return The behavior.
         */
        int GetBackgroundBehavior() const{return background_behavior_;}

        /**
         * Sets the vertices of the line that acts as the trigger.
         *
         * @param[in] point1 One of the vertices of the line.
         * @param[in] point2 One of the vertices of the line.
         */
        void SetPoints(const Ogre::Vector3& point1, const Ogre::Vector3& point2);

        /**
         * Retrieves the first vertex of the line that acts as trigger.
         *
         * @return The first vertex.
         */
        const Ogre::Vector3& GetPoint1() const;

        /**
         * Retrieves the second vertex of the line that acts as trigger.
         *
         * @return The second vertex.
         */
        const Ogre::Vector3& GetPoint2() const;

        /**
         * Check if the line has been approached.
         *
         * @return True if the playable entity solid radius has collided with the line and has not
         * existed yet, false otherwise.
         */
        const bool CheckApproached();

        /**
         * Sets if the the playable entity has approached the line.
         *
         * Must be set to true when the playable entity's solid radius touches the line while
         * manually moving, and to false when the playable entity is not near the line.
         *
         * @param[in] approached If the line has been approached.
         */
        void SetApproached(const bool approached);

        /**
         * Check if the line has been crossed.
         *
         * @return True if the playable entity's center has collided with the line and has not
         * existed yet (exit as in the line being outside the entity solid radius), false otherwise.
         */
        const bool CheckCrossed();

        /**
         * Sets if the the playable entity has crossed the line.
         *
         * Must be set to true when the playable entity's center touches the line while
         * manually moving, and to false when the playable entity is not near the line.
         *
         * @param[in] crossed If the line has been approached.
         */
        void SetCrossed(const bool crossed);

        /**
         * Checks if the on_near_once event has been fired.
         *
         * @return True if the on_near_once event has been fired and the entity has not yet exited
         * the line (exit as in the line being outside the entity solid radius), and false if the
         * playable entity has approached the line but the event has not been triggered yet.
         */
        const bool CheckNearSingleEventTriggered();

        /**
         * Sets if the on_near_once have been triggered.
         *
         * Must be set to true when it's run, and to false when the playable entity is not near the
         * line.
         *
         * @param[in] triggered If the on_near_once has been triggered.
         */
        void SetNearSingleEventTriggered(const bool triggered);

        /**
         * Checks if the cooldown that prevents caling the on_near event multiple times has ended.
         *
         * After the on_near script is run, a cooltime of a number of frames is set before running
         * it again. This is because most of the time this trigger checks for a key, and if its
         * pressed, is run multiple times.
         *
         * @return The number of frames remaining in the cooldown. If it's 0, the on_near event can
         * be called again. If not, {@see DecreaseNearEventCooldown} must be called.
         */
        const int GetNearEventCooldown();

        /**
         * Decreases the cooldown time required between calls to on_near event by one.
         *
         * After the on_near script is run, a cooltime of a number of frames is set before running
         * it again. This is because most of the time this trigger checks for a key, and if its
         * pressed, is run multiple times.
         */
        void DecreaseNearEventCooldown();

        /**
         * Resets the cooldown time required between calls to on_near event.
         *
         * After the on_near script is run, a cooltime of a number of frames is set before running
         * it again. This is because most of the time this trigger checks for a key, and if its
         * pressed, is run multiple times.
         *
         * Must be called after firing the on_near event. After calling this, the cooldown will be
         * reset, and all frames must be waited before calling it again.
         */
        void ResetNearEventCooldown();

        /**
         * Clears the proximity statuses and event triggering statuses.
         *
         * Can be called once the playable entity leaves the line.
         */
        void Clear();

    protected:

        /**
         * The name of the trigger.
         */
        Ogre::String name_;

        /**
         * Indicates if the trigger is enabled or disabled.
         */
        bool enabled_;

        /**
         * The slip flag of the line.
         */
        bool slip_ = false;

        /**
         * One of the vertices of the trigger line.
         */
        Ogre::Vector3 point_1_;

        /**
         * One of the vertices of the trigger line.
         */
        Ogre::Vector3 point_2_;

    private:

        /**
         * Area of the background the line changes.
         */
        int background_area_ = 0;

        /**
         * Layer of the area of the background the line changes.
         */
        int background_state_ = 0;

        /**
         * What the line does to the background, -1 if it does nothing.
         */
        int background_behavior_ = -1;

        /**
         * Frames to cooldown after triggering on_near event
         *
         * After the on_near script is run, a cooltime of a number of frames is set before running
         * it again. This is because most of the time this trigger checks for a key, and if its
         * pressed, is run multiple times.
         */
        static int NEAR_EVENT_COOLDOWN_FRAMES;

        /**
         * The last event that was fired, for the debug overlay.
         */
        Ogre::String last_event_;

        /**
         * System time of the last event, in seconds.
         */
        float last_event_time_ = -100.0f;

        /**
         * The events the script of the trigger has, for the debug overlay. It is found the first
         * time it is needed.
         */
        Ogre::String debug_events_;

        /**
         * True when debug_events_ has been found.
         */
        bool debug_events_found_ = false;

        /**
         * Indicates if the playable entity has approached the line.
         */
        bool approached_;

        /**
         * Indicates if the playable entity has crossed the line.
         */
        bool crossed_;

        /**
         * Indicates if the near_once event has been triggered.
         */
        bool near_single_event_triggered_;

        /**
         * Remaining frames to cooldown after triggering on_near event
         *
         * After the on_near script is run, a cooltime of a number of frames is set before running
         * it again. This is because most of the time this trigger checks for a key, and if its
         * pressed, is run multiple times.
         */
        int near_event_cooldown_;

};

