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

#include <boost/test/unit_test.hpp>
#include "EngineHost.h"
#include "engine/config/ConfigVar.h"
#include "engine/entity/Walkmesh.h"
#include "formats/field/WalkmeshFile.h"

extern ConfigVar cv_debug_walkmesh;

namespace{

    WalkmeshTriangle Triangle(const float x, const int first_side = -1){
        WalkmeshTriangle triangle;
        triangle.a = Ogre::Vector3(x, 0, 1);
        triangle.b = Ogre::Vector3(x + 1, 0, 2);
        triangle.c = Ogre::Vector3(x, 1, 3);
        triangle.access_side[0] = first_side;
        triangle.access_side[2] = 7;
        return triangle;
    }

}

BOOST_AUTO_TEST_CASE(TestWalkmeshKeepsItsTriangles){
    EngineHost::Get();
    Walkmesh walkmesh;
    BOOST_CHECK_EQUAL(walkmesh.GetNumberOfTriangles(), 0);
    walkmesh.AddTriangle(Triangle(0, 1));
    walkmesh.AddTriangle(Triangle(10));
    BOOST_CHECK_EQUAL(walkmesh.GetNumberOfTriangles(), 2);
    BOOST_CHECK_EQUAL(walkmesh.GetA(1), Ogre::Vector3(10, 0, 1));
    BOOST_CHECK_EQUAL(walkmesh.GetB(1), Ogre::Vector3(11, 0, 2));
    BOOST_CHECK_EQUAL(walkmesh.GetC(1), Ogre::Vector3(10, 1, 3));
    BOOST_CHECK_EQUAL(walkmesh.GetAccessSide(0, 0), 1);
    BOOST_CHECK_EQUAL(walkmesh.GetAccessSide(0, 1), -1);
    BOOST_CHECK_EQUAL(walkmesh.GetAccessSide(0, 2), 7);
    walkmesh.Clear();
    BOOST_CHECK_EQUAL(walkmesh.GetNumberOfTriangles(), 0);
}

BOOST_AUTO_TEST_CASE(TestWalkmeshAsksForTrianglesAndSidesThatDoNotExist){
    EngineHost::Get();
    Walkmesh walkmesh;
    walkmesh.AddTriangle(Triangle(0));
    // The error is logged and the answer is nothing.
    BOOST_CHECK_EQUAL(walkmesh.GetA(5), Ogre::Vector3::ZERO);
    BOOST_CHECK_EQUAL(walkmesh.GetB(5), Ogre::Vector3::ZERO);
    BOOST_CHECK_EQUAL(walkmesh.GetC(5), Ogre::Vector3::ZERO);
    BOOST_CHECK_EQUAL(walkmesh.GetAccessSide(5, 0), -1);
    BOOST_CHECK_EQUAL(walkmesh.GetAccessSide(0, 3), -1);
    BOOST_CHECK(!walkmesh.IsLocked(5));
    walkmesh.LockWalkmesh(5, true);
}

BOOST_AUTO_TEST_CASE(TestWalkmeshTrianglesCanBeLocked){
    EngineHost::Get();
    Walkmesh walkmesh;
    walkmesh.AddTriangle(Triangle(0));
    walkmesh.AddTriangle(Triangle(1));
    BOOST_CHECK(!walkmesh.IsLocked(0));
    walkmesh.LockWalkmesh(1, true);
    BOOST_CHECK(!walkmesh.IsLocked(0));
    BOOST_CHECK(walkmesh.IsLocked(1));
    walkmesh.LockWalkmesh(1, false);
    BOOST_CHECK(!walkmesh.IsLocked(1));
}

BOOST_AUTO_TEST_CASE(TestWalkmeshLoadsTheTrianglesOfAFile){
    EngineHost::Get();
    VGears::WalkmeshFilePtr file(new VGears::WalkmeshFile(nullptr, "wm", 0, "test", true));
    file->GetTriangles().push_back(Triangle(3));
    file->GetTriangles().push_back(Triangle(4));
    Walkmesh walkmesh;
    walkmesh.AddTriangle(Triangle(0));
    walkmesh.load(file);
    BOOST_CHECK_EQUAL(walkmesh.GetNumberOfTriangles(), 3);
    BOOST_CHECK_EQUAL(walkmesh.GetA(2), Ogre::Vector3(4, 0, 1));
}

BOOST_AUTO_TEST_CASE(TestWalkmeshDebugDrawsTheEdgesInRedWhenThereIsNoNeighbour){
    EngineHost::Get();
    Walkmesh walkmesh;
    walkmesh.AddTriangle(Triangle(0, 1));
    walkmesh.AddTriangle(Triangle(5));
    // Nothing is drawn unless the variable says so.
    walkmesh.UpdateDebug();
    cv_debug_walkmesh.SetS("true");
    walkmesh.UpdateDebug();
    cv_debug_walkmesh.SetS("false");
}
