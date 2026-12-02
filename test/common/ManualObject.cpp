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
#include <OgreMeshManager.h>
#include <OgreSubMesh.h>
#include "EngineHost.h"
#include "common/ManualObject.h"

namespace{

    Ogre::MeshPtr NewMesh(const std::string& name){
        EngineHost::Get();
        return Ogre::MeshManager::getSingleton().createManual(name, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
    }

}

BOOST_AUTO_TEST_CASE(TestManualObjectBuildsASectionWithAllItsBuffers){
    Ogre::MeshPtr mesh = NewMesh("manual_all.mesh");
    VGears::ManualObject object(mesh.get());
    object.begin("section", "BaseWhite", 3, 3);
    for (int i = 0; i < 3; ++ i){
        object.position(Ogre::Vector3(static_cast<float>(i), static_cast<float>(i * 2), 0));
        object.normal(Ogre::Vector3(0, 0, 1));
        object.colour(Ogre::ColourValue(1, 0, 0, 1));
        object.textureCoord(Ogre::Vector2(0.5f, 0.5f));
        object.index(i);
    }
    object.bone(0, 1, 0.5f);
    object.end();
    BOOST_REQUIRE_EQUAL(mesh->getNumSubMeshes(), 1u);
    Ogre::SubMesh* section = mesh->getSubMesh(0);
    BOOST_CHECK_EQUAL(section->getMaterialName(), "BaseWhite");
    BOOST_CHECK_EQUAL(section->vertexData->vertexCount, 3u);
    BOOST_CHECK_EQUAL(section->indexData->indexCount, 3u);
    BOOST_CHECK(section->vertexData->vertexDeclaration->findElementBySemantic(Ogre::VES_POSITION) != nullptr);
    BOOST_CHECK(section->vertexData->vertexDeclaration->findElementBySemantic(Ogre::VES_NORMAL) != nullptr);
    BOOST_CHECK(section->vertexData->vertexDeclaration->findElementBySemantic(Ogre::VES_DIFFUSE) != nullptr);
    BOOST_CHECK(section->vertexData->vertexDeclaration->findElementBySemantic(Ogre::VES_TEXTURE_COORDINATES) != nullptr);
    // The bounds follow the positions.
    // (Ogre makes the bounds a little bigger than the points.)
    BOOST_CHECK_CLOSE(mesh->getBounds().getMaximum().x, 2.0f, 2.0f);
    BOOST_CHECK_CLOSE(mesh->getBounds().getMaximum().y, 4.0f, 2.0f);
    BOOST_CHECK_CLOSE(mesh->getBoundingSphereRadius(), Ogre::Vector3(2, 4, 0).length(), 0.01f);
}

BOOST_AUTO_TEST_CASE(TestManualObjectBuffersAreOptional){
    Ogre::MeshPtr mesh = NewMesh("manual_position.mesh");
    VGears::ManualObject object(mesh.get());
    object.begin("section", "BaseWhite", 1, 0);
    object.position(Ogre::Vector3(1, 1, 1));
    object.end();
    BOOST_CHECK(mesh->getSubMesh(0)->vertexData->vertexDeclaration->findElementBySemantic(Ogre::VES_NORMAL) == nullptr);
    // Another section can be made after the first one ends.
    object.begin("second", "BaseWhite", 1, 0);
    object.position(Ogre::Vector3(-5, 0, 0));
    object.end();
    BOOST_CHECK_EQUAL(mesh->getNumSubMeshes(), 2u);
    BOOST_CHECK_CLOSE(mesh->getBounds().getMinimum().x, -5.0f, 2.0f);
}

BOOST_AUTO_TEST_CASE(TestManualObjectRefusesWrongOrders){
    Ogre::MeshPtr mesh = NewMesh("manual_wrong.mesh");
    VGears::ManualObject object(mesh.get());
    BOOST_CHECK_THROW(object.end(), Ogre::Exception);
    BOOST_CHECK_THROW(object.begin("section", "BaseWhite", 0, 0), Ogre::Exception);
    object.begin("section", "BaseWhite", 1, 0);
    BOOST_CHECK_THROW(object.begin("again", "BaseWhite", 1, 0), Ogre::Exception);
    object.position(Ogre::Vector3(0, 0, 0));
    object.end();
}
