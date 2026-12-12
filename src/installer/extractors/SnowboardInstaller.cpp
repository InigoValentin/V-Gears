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

#include <iomanip>
#include <fstream>
#include <iostream>
#include <sstream>
#include <Ogre.h>
#include <OgreMaterialSerializer.h>
#include <OgreMeshSerializer.h>
#include "common/ManualObject.h"
#include "installer/extractors/SnowboardInstaller.h"
#include "installer/formats/SnowboardModels.h"
#include "installer/formats/TexFile.h"

namespace{

    const char* const MATERIAL_PREFIX = "snowboard/";
    const char* const COLOUR_MATERIAL = "snowboard/colour";
    /** The TMD files, and the prefix of the names of their meshes. */
    const std::pair<const char*, const char*> MODELS[] = {{"for_ev.tmd", "ev"}, {"for_gs.tmd", "gs"}};
    const char* const TEXTURE_EXTENSION = ".tex";

    std::string TextureFile(const std::string& name){return "snowboard_" + name + ".png";}
}

SnowboardInstaller::SnowboardInstaller(const std::string& data_dir): data_dir_(data_dir){}

std::string SnowboardInstaller::OutputDir() const{return data_dir_ + "minigame/snowboard/";}

void SnowboardInstaller::Install(
  WorldArchive& archive, const SnowboardExe::Tables& exe, const std::vector<SnowboardRider::Rider>& riders,
  const SnowboardObjects::Objects* objects
){
    exe_ = exe;
    try{
        ConvertTextures(archive);
        // The meshes keep their materials only if they exist.
        CreateMaterials();
        for (const auto& model : MODELS){
            bool found = false;
            for (const VGears::LGPArchive::FileEntry& entry : archive.Entries()){
                if (WorldArchive::LowerName(entry) != model.first || !archive.Contains(entry)) continue;
                ConvertModels(TmdFile(archive.Read(entry)), model.second);
                found = true;
            }
            if (!found) std::cerr << "[ERROR] The snowboard archive has no " << model.first << std::endl;
        }
        WriteMaterials();
        std::ofstream script(OutputDir() + "snowboard.lua");
        script << SnowboardExe::ToLua(exe_);
        if (!script) std::cerr << "[ERROR] Could not write snowboard.lua" << std::endl;
        if (!riders.empty()){
            std::ofstream rider_script(OutputDir() + "snowboard_riders.lua");
            rider_script << SnowboardRider::ToLua(riders);
            if (!rider_script) std::cerr << "[ERROR] Could not write snowboard_riders.lua" << std::endl;
        }
        if (objects != nullptr){
            std::ofstream object_script(OutputDir() + "snowboard_objects.lua");
            object_script << SnowboardObjects::ToLua(*objects);
            if (!object_script) std::cerr << "[ERROR] Could not write snowboard_objects.lua" << std::endl;
        }
        if (untextured_ > 0){
            std::cerr << "[WARNING] " << untextured_ << " triangles of the snowboard models have no texture"
              << std::endl;
        }
    }
    catch (const std::exception& ex){
        std::cerr << "[ERROR] Converting the snowboard minigame: " << ex.what() << std::endl;
    }
}

void SnowboardInstaller::ConvertTextures(WorldArchive& archive){
    for (const VGears::LGPArchive::FileEntry& entry : archive.Entries()){
        const std::string name = WorldArchive::LowerName(entry);
        if (name.size() <= 4 || name.compare(name.size() - 4, 4, TEXTURE_EXTENSION) != 0) continue;
        if (!archive.Contains(entry)) continue;
        const std::string base = name.substr(0, name.size() - 4);
        try{
            TexFile texture(archive.Open(entry));
            texture.SavePng(OutputDir() + TextureFile(base), 0);
            sizes_[base] = {static_cast<int>(texture.GetWidth()), static_cast<int>(texture.GetHeight())};
            // The font of the texts over the race, the window of the result and its pictures are images of the
            // interface too.
            bool interface = base == exe_.hud.texture || base == exe_.results.window_texture;
            for (const SnowboardExe::Picture& picture : exe_.results.pictures) interface |= base == picture.texture;
            if (interface) texture.SavePng(data_dir_ + "ui/images/snowboard/" + base + ".png", 0);
        }
        catch (const std::exception& ex){
            std::cerr << "[ERROR] Texture export failed for " << name << ": " << ex.what() << std::endl;
        }
    }
}

void SnowboardInstaller::ConvertModels(const TmdFile& tmd, const std::string& prefix){
    Ogre::MeshManager& meshes = Ogre::MeshManager::getSingleton();
    const std::vector<TmdFile::Object>& objects = tmd.GetObjects();
    for (size_t o = 0; o < objects.size(); ++ o){
        const TmdFile::Object& object = objects[o];
        if (object.triangles.empty()) continue;
        // The triangles of each material go together, in a part of the mesh.
        std::map<std::string, std::vector<std::pair<const TmdFile::Triangle*, SnowboardModels::TextureCoordinates>>>
          parts;
        for (const TmdFile::Triangle& triangle : object.triangles){
            SnowboardModels::TextureCoordinates place;
            std::string material = COLOUR_MATERIAL;
            if (triangle.textured){
                place = SnowboardModels::Locate(triangle, exe_.textures);
                if (place.texture >= 0 && sizes_.count(exe_.textures[place.texture].name) > 0)
                    material = MATERIAL_PREFIX + exe_.textures[place.texture].name;
                else ++ untextured_;
            }
            parts[material].push_back({&triangle, place});
        }
        std::ostringstream name;
        name << "snowboard_" << prefix << "_" << std::setw(3) << std::setfill('0') << o << ".mesh";
        Ogre::MeshPtr mesh = meshes.createManual(name.str(), Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
        {
            VGears::ManualObject manual(mesh.get());
            for (const auto& part : parts){
                const bool textured = part.first != COLOUR_MATERIAL;
                std::pair<int, int> size{1, 1};
                if (textured) size = sizes_.at(part.first.substr(std::string(MATERIAL_PREFIX).size()));
                const size_t count = part.second.size() * 3;
                manual.begin(part.first, part.first, count, count);
                uint32_t index = 0;
                for (const auto& entry : part.second){
                    const TmdFile::Triangle& triangle = *entry.first;
                    // The engine has y up and z to the viewer; the PlayStation, y down and z away from it.
                    for (int i = 2; i >= 0; -- i){
                        const TmdFile::Vertex& vertex = object.vertices[triangle.vertices[i]];
                        manual.position(Ogre::Vector3(vertex.x, -vertex.y, -vertex.z));
                        // The colour of a textured triangle isn't applied to its texture.
                        if (textured) manual.colour(Ogre::ColourValue::White);
                        else{
                            const TmdFile::Colour& colour = triangle.colours[i];
                            manual.colour(Ogre::ColourValue(colour.r / 255.0f, colour.g / 255.0f, colour.b / 255.0f));
                        }
                        if (textured){
                            const std::array<std::array<float, 2>, 3> places = SnowboardModels::Normalise(
                              triangle, entry.second, exe_.textures, exe_.places, size.first, size.second,
                              prefix == "gs"
                            );
                            manual.textureCoord(Ogre::Vector2(places[i][0], places[i][1]));
                        }
                        manual.index(index ++);
                    }
                }
                manual.end();
            }
        }
        // The meshes have no normals, and the engine refuses buffers bound with a gap where they would be.
        for (Ogre::SubMesh* submesh : mesh->getSubMeshes())
            if (submesh->vertexData != nullptr) submesh->vertexData->closeGapsInBindings();
        Ogre::MeshSerializer serializer;
        serializer.exportMesh(mesh.get(), OutputDir() + name.str());
        meshes.remove(mesh);
    }
}

void SnowboardInstaller::CreateMaterials(){
    Ogre::MaterialManager& manager = Ogre::MaterialManager::getSingleton();
    std::vector<std::string> names = {COLOUR_MATERIAL};
    for (const auto& size : sizes_) names.push_back(MATERIAL_PREFIX + size.first);
    for (const std::string& name : names){
        if (manager.resourceExists(name, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME))
            manager.remove(name, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
        Ogre::MaterialPtr material = manager.create(name, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
        Ogre::Pass* pass = material->getTechnique(0)->getPass(0);
        // The polygons aren't lit: they have the colours of their vertices, or the ones of their textures.
        pass->setLightingEnabled(false);
        pass->setCullingMode(Ogre::CULL_NONE);
        if (name != COLOUR_MATERIAL){
            pass->setAlphaRejectFunction(Ogre::CMPF_GREATER);
            pass->setAlphaRejectValue(0);
            Ogre::TextureUnitState* unit = pass->createTextureUnitState();
            unit->setTextureName(TextureFile(name.substr(std::string(MATERIAL_PREFIX).size())));
            unit->setNumMipmaps(0);
            unit->setTextureFiltering(Ogre::TFO_NONE);
        }
        materials_.push_back(material);
    }
}

void SnowboardInstaller::WriteMaterials(){
    Ogre::MaterialSerializer serializer;
    for (const Ogre::MaterialPtr& material : materials_) serializer.queueForExport(material);
    serializer.exportQueued(OutputDir() + "snowboard.material");
    for (const Ogre::MaterialPtr& material : materials_) Ogre::MaterialManager::getSingleton().remove(material);
    materials_.clear();
}
