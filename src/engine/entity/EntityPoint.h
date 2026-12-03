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
#include <tuple>
#include <OgreRoot.h>

/**
 * An entity point.
 */
class EntityPoint{

    public:

        /**
         * Constructor.
         *
         * @param[in] name Name of the entity point.
         */
        EntityPoint(const Ogre::String& name);

        /**
         * Destructor.
         */
        virtual ~EntityPoint();

        /**
         * Draws the point as a small cross with its name, if the triggers overlay is on (see
         * EntityTrigger::GetDebugLevel).
         *
         * @param[in] player_position Position of the player, nullptr if there is no player. Only
         * the names of the points near the player are written.
         */
        void UpdateDebug(const Ogre::Vector3* player_position);

        /**
         * Retrieves the entity point name.
         *
         * @return The name of the entity point.
         */
        const Ogre::String& GetName() const;

        /**
         * Sets the point position.
         *
         * @param[in] point The new point position
         */
        void SetPosition(const Ogre::Vector3& point);

        /**
         * Retrieves the point position.
         *
         * @return The point position.
         */
        const Ogre::Vector3& GetPosition() const;

        /**
         * Retrieves the point position for Lua scripts.
         *
         * @return The X, Y and Z coordinates.
         */
        std::tuple<float, float, float> ScriptGetPosition() const;

        /**
         * Sets the point orientation.
         *
         * @param[in] rotation The new orientation (0-360).
         */
        void SetRotation(const float rotation);

        /**
         * Retrieves the point orientation.
         *
         * @return The point orientation.
         */
        float GetRotation() const;

        /**
         * Retrieves the point orientation.
         *
         * @return The point orientation.
         */
        float ScriptGetRotation() const;

    protected:

        /**
         * The entity point name.
         */
        Ogre::String name_;

        /**
         * The entity point's position.
         */
        Ogre::Vector3 position_;

        /**
         * The entity point's orientation.
         */
        float rotation_;
};
