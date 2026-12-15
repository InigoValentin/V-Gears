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

#include <fstream>
#include <iostream>
#include <sstream>
#include <Ogre.h>
#include <OgreMaterialSerializer.h>
#include <OgreMeshSerializer.h>
#include "common/ManualObject.h"
#include "installer/extractors/ChocoboRaceInstaller.h"

namespace{

    const char* const COLOUR_MATERIAL = "chocobo/colour";
    const char* const TRACK_NAMES[2] = {"long", "short"};
    const char* const WAT_NAME = "chocobo.wat";
}

ChocoboRaceInstaller::ChocoboRaceInstaller(const std::string& data_dir): data_dir_(data_dir){}

std::string ChocoboRaceInstaller::OutputDir() const{return data_dir_ + "minigame/chocobo/";}

void ChocoboRaceInstaller::Install(WorldArchive& archive){
    try{
        std::array<ChocoboTrack::Track, 2> tracks;
        bool found = false;
        for (const VGears::LGPArchive::FileEntry& entry : archive.Entries()){
            if (WorldArchive::LowerName(entry) != WAT_NAME || !archive.Contains(entry)) continue;
            tracks = ChocoboTrack::Read(archive.Read(entry));
            found = true;
        }
        if (!found){
            std::cerr << "[ERROR] The chocobo archive has no " << WAT_NAME << std::endl;
            return;
        }
        Ogre::MaterialManager& manager = Ogre::MaterialManager::getSingleton();
        if (manager.resourceExists(COLOUR_MATERIAL, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME))
            manager.remove(COLOUR_MATERIAL, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
        Ogre::MaterialPtr material = manager.create(
          COLOUR_MATERIAL, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME
        );
        Ogre::Pass* pass = material->getTechnique(0)->getPass(0);
        // The polygons aren't lit: they have the colours that the file gives them.
        pass->setLightingEnabled(false);
        pass->setCullingMode(Ogre::CULL_NONE);
        for (int i = 0; i < 2; ++ i){
            WriteMesh(tracks[i].polygons, std::string("chocobo_") + TRACK_NAMES[i]);
            WriteMesh(tracks[i].dome, std::string("chocobo_") + TRACK_NAMES[i] + "_sky");
        }
        Ogre::MaterialSerializer serializer;
        serializer.queueForExport(material);
        serializer.exportQueued(OutputDir() + "chocobo.material");
        manager.remove(material);
        std::ofstream script(OutputDir() + "chocobo.lua");
        script << ToLua(tracks);
        if (!script) std::cerr << "[ERROR] Could not write chocobo.lua" << std::endl;
    }
    catch (const std::exception& ex){
        std::cerr << "[ERROR] Converting the chocobo race: " << ex.what() << std::endl;
    }
}

void ChocoboRaceInstaller::WriteMesh(
  const std::vector<ChocoboTrack::Polygon>& polygons, const std::string& name
) const{
    if (polygons.empty()) return;
    Ogre::MeshManager& meshes = Ogre::MeshManager::getSingleton();
    Ogre::MeshPtr mesh = meshes.createManual(
      name + ".mesh", Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME
    );
    {
        VGears::ManualObject manual(mesh.get());
        size_t count = 0;
        for (const ChocoboTrack::Polygon& polygon : polygons) count += polygon.quad ? 6 : 3;
        manual.begin(COLOUR_MATERIAL, COLOUR_MATERIAL, count, count);
        uint32_t index = 0;
        for (const ChocoboTrack::Polygon& polygon : polygons){
            // A quad is the triangles 0 1 2 and 1 3 2: its vertices go in a Z, as in the PlayStation.
            static const int QUAD[6] = {0, 1, 2, 2, 1, 3};
            static const int TRIANGLE[3] = {0, 1, 2};
            const int* order = polygon.quad ? QUAD : TRIANGLE;
            for (int i = 0; i < (polygon.quad ? 6 : 3); ++ i){
                const auto& vertex = polygon.vertices[order[i]];
                // The engine has y up and z to the viewer; the PlayStation, y down and z away from it.
                manual.position(Ogre::Vector3(vertex[0], -vertex[1], -vertex[2]));
                manual.colour(Ogre::ColourValue(
                  polygon.colour[0] / 255.0f, polygon.colour[1] / 255.0f, polygon.colour[2] / 255.0f
                ));
                manual.index(index ++);
            }
        }
        manual.end();
    }
    // The meshes have no normals, and the engine refuses buffers bound with a gap where they would be.
    for (Ogre::SubMesh* submesh : mesh->getSubMeshes())
        if (submesh->vertexData != nullptr) submesh->vertexData->closeGapsInBindings();
    Ogre::MeshSerializer serializer;
    serializer.exportMesh(mesh.get(), OutputDir() + name + ".mesh");
    meshes.remove(mesh);
}

std::string ChocoboRaceInstaller::ToLua(const std::array<ChocoboTrack::Track, 2>& tracks){
    std::ostringstream out;
    out << "-- The tracks of the chocobo race, from chocobo.wat of the game. The guides are the left and the right\n"
        << "-- side of the track at each place, as {x, y, z} of the file (y down).\n"
        << "ChocoboData = ChocoboData or {}\n"
        << "ChocoboData.tracks = {\n";
    for (int i = 0; i < 2; ++ i){
        out << "    " << TRACK_NAMES[i] << " = {\n        guides = {\n";
        for (const ChocoboTrack::Guide& guide : tracks[i].guides){
            out << "            {left = {" << guide.left[0] << ", " << guide.left[1] << ", " << guide.left[2]
                << "}, right = {" << guide.right[0] << ", " << guide.right[1] << ", " << guide.right[2] << "}},\n";
        }
        out << "        },\n    },\n";
    }
    out << "}\n";
    return out.str();
}
