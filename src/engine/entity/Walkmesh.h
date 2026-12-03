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

#include <Ogre.h>
#include <vector>
#include "formats/field/WalkmeshTriangle.h"

namespace VGears{
    typedef Ogre::SharedPtr<class WalkmeshFile> WalkmeshFilePtr;
}

/**
 * A walkmesh.
 */
class Walkmesh{

    public:

        /**
         * Constructor.
         */
        Walkmesh();

        /**
         * Destructor.
         */
        virtual ~Walkmesh();

        /**
         * Draws the walkmesh, if the debug variable asks for it.
         *
         * The edges that can't be crossed are red (they have no neighbour, or the neighbour is
         * locked) and the ones that lead to another triangle are faint white. Locked triangles are
         * hatched in orange. The triangle of the player is hatched in green. At level 2 the
         * triangles near the player also have their number.
         *
         * @param[in] player_triangle Triangle the player is on, -1 if there is no player.
         * @param[in] player_position Position of the player, to show only the numbers of the
         * triangles around it.
         */
        void UpdateDebug(
          const int player_triangle = -1, const Ogre::Vector3& player_position = Ogre::Vector3::ZERO
        );

        /**
         * Deletes all the triangles in the walkmesh.
         */
        void Clear();

        /**
         * Adds a triangle to the walkmesh.
         *
         * @param[in] triangle Triangle to add.
         */
        void AddTriangle(const WalkmeshTriangle& triangle);

        /**
         * Checks which other triangle is accessed from one side of a triangle.
         *
         * @param[in] triangle_id Triangle.
         * @param[in] side The side index in the triangle.
         * @return The id of the triangle accessed from the indicated triangle and side, or -1 if
         * no triangle can be accessed.
         */
        int GetAccessSide(unsigned int triangle_id, unsigned char side) const;

        /**
         * Retrieves the first side of a triangle.
         *
         * @param[in] triangle_id ID of the triangle.
         * @return The side of the triangle. Ogre::Vector3::ZERO if the triangle doesn't exist.
         */
        const Ogre::Vector3& GetA(unsigned int triangle_id) const;

        /**
         * Retrieves the second side of a triangle.
         *
         * @param[in] triangle_id ID of the triangle.
         * @return The side of the triangle. Ogre::Vector3::ZERO if the triangle doesn't exist.
         */
        const Ogre::Vector3& GetB(unsigned int triangle_id) const;

        /**
         * Retrieves the third side of a triangle.
         *
         * @param[in] triangle_id ID of the triangle.
         * @return The side of the triangle. Ogre::Vector3::ZERO if the triangle doesn't exist.
         */
        const Ogre::Vector3& GetC(unsigned int triangle_id) const;

        /**
         * Counts the triangles in the walkmesh.
         *
         * @return The number of triangles in the walkmesh.
         */
        int GetNumberOfTriangles() const;

        /**
         * Locks or unlocks a triangle.
         *
         * @param[in] triangle_id ID of the triangle.
         * @param[in] lock True to lock, false to unlock.
         */
        void LockWalkmesh(unsigned int triangle_id, bool lock);

        /**
         * Checks if a triangle is locked.
         *
         * @param[in] triangle_id ID of the trinagle.
         * @return True if the triangle is locked, false otherwise.
         */
        bool IsLocked(unsigned int triangle_id) const;

        /**
         * Loads a walkmesh from a file.
         *
         * @param[in] walkmesh Walkmesh file.
         */
        virtual void load(const VGears::WalkmeshFilePtr &walkmesh);

    private:

        /**
         * The list of triangles.
         */
        std::vector<WalkmeshTriangle> triangles_;
};

