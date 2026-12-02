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

#include <boost/filesystem.hpp>
#include <boost/test/unit_test.hpp>
#include <OgreMaterialManager.h>
#include <OgreMeshManager.h>
#include <OgreSkeletonManager.h>
#include <OgreSubMesh.h>
#include "EngineHost.h"
#include "common/ManualObject.h"
#include "installer/extractors/BattleMeshExporter.h"

namespace{

    struct Folder{
        boost::filesystem::path dir = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path();
        Folder(){EngineHost::Get(); boost::filesystem::create_directories(dir / "battle" / "models" / "model_a");}
        ~Folder(){boost::filesystem::remove_all(dir);}
        std::string Data() const{return dir.string() + "/";}
    };

    // A mesh of one triangle with a skeleton of one bone and the material, as the converter of the models leaves them.
    Ogre::MeshPtr Model(const std::string& name, const std::string& material, const bool with_geometry, const int sections = 1){
        EngineHost::Get();
        Ogre::SkeletonPtr skeleton = Ogre::SkeletonManager::getSingleton().create(
          name + ".skel", Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME, true);
        skeleton->createBone("root");
        Ogre::MeshPtr mesh = Ogre::MeshManager::getSingleton().createManual(name, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
        if (with_geometry){
            VGears::ManualObject object(mesh.get());
            for (int section = 0; section < sections; ++ section){
                object.begin("section" + std::to_string(section), material, 3, 3);
                for (int i = 0; i < 3; ++ i){
                    object.position(Ogre::Vector3(static_cast<float>(i), 0, 0));
                    object.normal(Ogre::Vector3(0, 0, 1));
                    object.textureCoord(Ogre::Vector2(0, 0));
                    object.index(i);
                    object.bone(i, 0, 1.0f);
                }
                object.end();
            }
        }
        mesh->setSkeletonName(name + ".skel");
        return mesh;
    }

    void MakeMaterial(const std::string& name, const std::string& texture){
        Ogre::MaterialPtr material = Ogre::MaterialManager::getSingleton().create(name, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
        material->getTechnique(0)->getPass(0)->createTextureUnitState(texture);
    }

}

BOOST_AUTO_TEST_CASE(TestBattleMeshExporterWritesTheMeshTheSkeletonAndTheMaterials){
    Folder folder;
    MakeMaterial("exporter_material_a", "texture.tex");
    Ogre::MeshPtr mesh = Model("exporter_a.mesh", "exporter_material_a", true);
    BattleMeshExporter exporter(folder.Data());
    exporter.Export("model_a/", mesh);
    const boost::filesystem::path models = folder.dir / "battle" / "models" / "model_a";
    BOOST_CHECK(boost::filesystem::exists(models / "exporter_a.mesh"));
    BOOST_CHECK(boost::filesystem::exists(models / "exporter_a.skeleton"));
    BOOST_CHECK(boost::filesystem::exists(models / "exporter_a.material"));
    // The materials of the model are its own, and the textures are the images of the folder of the model.
    BOOST_CHECK_EQUAL(mesh->getSubMesh(0)->getMaterialName(), "model_a/exporter_a/exporter_material_a");
    BOOST_CHECK_EQUAL(mesh->getSkeletonName(), "model_a/exporter_a.skeleton");
    Ogre::MaterialPtr own = Ogre::MaterialManager::getSingleton().getByName("model_a/exporter_a/exporter_material_a");
    BOOST_REQUIRE(own != nullptr);
    BOOST_CHECK_EQUAL(own->getTechnique(0)->getPass(0)->getTextureUnitState(0)->getTextureName(), "model_a/texture.png");
}

BOOST_AUTO_TEST_CASE(TestBattleMeshExporterExportsAModelWithoutGeometryAsAnEmptyMesh){
    Folder folder;
    Ogre::MeshPtr mesh = Model("exporter_empty.mesh", "", false);
    BattleMeshExporter exporter(folder.Data());
    exporter.Export("model_a/", mesh);
    BOOST_CHECK(boost::filesystem::exists(folder.dir / "battle" / "models" / "model_a" / "exporter_empty.mesh"));
    // No bounds before, and the small ones that it was given.
    BOOST_CHECK(mesh->getBoundingSphereRadius() > 0);
    // There are no materials to write.
    BOOST_CHECK(!boost::filesystem::exists(folder.dir / "battle" / "models" / "model_a" / "exporter_empty.material"));
}

BOOST_AUTO_TEST_CASE(TestBattleMeshExporterDoesNotWriteAMaterialTwice){
    Folder folder;
    MakeMaterial("exporter_material_b", "texture_b.tex");
    BattleMeshExporter exporter(folder.Data());
    // Two sections of the mesh use the same material: it is written once (Ogre would throw with nothing to write).
    Ogre::MeshPtr mesh = Model("exporter_b.mesh", "exporter_material_b", true, 2);
    BOOST_CHECK_NO_THROW(exporter.Export("model_a/", mesh));
    BOOST_CHECK_EQUAL(mesh->getNumSubMeshes(), 2u);
    BOOST_CHECK(boost::filesystem::exists(folder.dir / "battle" / "models" / "model_a" / "exporter_b.material"));
}

BOOST_AUTO_TEST_CASE(TestBattleMeshExporterExportsAMeshWithoutSkeleton){
    Folder folder;
    EngineHost::Get();
    MakeMaterial("exporter_material_c", "texture_c.tex");
    Ogre::MeshPtr mesh = Model("exporter_c.mesh", "exporter_material_c", true);
    mesh->setSkeletonName("");
    BattleMeshExporter exporter(folder.Data());
    BOOST_CHECK_NO_THROW(exporter.Export("model_a/", mesh));
    BOOST_CHECK(boost::filesystem::exists(folder.dir / "battle" / "models" / "model_a" / "exporter_c.mesh"));
    BOOST_CHECK(!boost::filesystem::exists(folder.dir / "battle" / "models" / "model_a" / "exporter_c.skeleton"));
}
