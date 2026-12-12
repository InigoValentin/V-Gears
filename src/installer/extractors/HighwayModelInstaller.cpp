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
#include <map>
#include <stdexcept>
#include <boost/filesystem.hpp>
#include <OgreMesh.h>
#include <OgreSubMesh.h>
#include "formats/model/RSDFileManager.h"
#include "installer/formats/TexFile.h"
#include <algorithm>
#include "HighwayModelInstaller.h"

void HighwayModelInstaller::Install(WorldArchive& archive, const HighwayExe::Tables& exe, const HighwayHud::Hud* hud){
    exe_ = exe;
    WorldModelInstaller::Install(archive);
    std::map<std::string, std::vector<u8>> files;
    for (const VGears::LGPArchive::FileEntry& entry : archive.Entries()){
        const std::string name = WorldArchive::LowerName(entry);
        if ((name == "aaaa.adr" || name == "baaa.bin") && archive.Contains(entry))
            files[name] = archive.Read(entry);
    }
    try{
        // ff7.exe runs an event when the units of road it has built, less the delay, pass its time; it builds
        // some before the chase starts, so in units gone by the delay is often negative.
        const int delay = exe_.rules.at(HighwayExe::TIMELINE_DELAY) - exe_.rules.at("road_prebuilt");
        HighwayData::Data data = HighwayData::Read(files["aaaa.adr"], files["baaa.bin"], delay);
        // The scenery goes on to the farthest that is seen at the end.
        const int frames = std::max(exe_.rules.at("story_frames"), exe_.rules.at("arcade_frames"));
        const int ahead = exe_.rules.at("road_drawn")
          + frames * exe_.rules.at("road_speed") / std::max(1, exe_.rules.at("segment_length"));
        data.paths = HighwayData::ReadPaths(files["aaaa.adr"], files["baaa.bin"]);
        data.story_track = HighwayData::ReadTrack(
          files["aaaa.adr"], files["baaa.bin"], false, data.story.duration + ahead, delay
        );
        data.arcade_track = HighwayData::ReadTrack(
          files["aaaa.adr"], files["baaa.bin"], true, data.arcade.duration + ahead, delay
        );
        ConvertPieces(data);
        ConvertRoadTextures();
        std::string script = HighwayData::ToLua(data, exe_);
        if (hud != nullptr) script += "HighwayData.hud = " + ConvertHud(*hud) + "\n";
        std::ofstream out(ModelsDir() + "highway.lua");
        out << script;
        if (!out) throw std::runtime_error("Could not write highway.lua");
    }
    catch (const std::exception& ex){
        std::cerr << "[ERROR] Reading the data of the motorbike chase: " << ex.what() << std::endl;
    }
}

void HighwayModelInstaller::ConvertPieces(const HighwayData::Data& data){
    std::set<int> used(exe_.background.begin(), exe_.background.end());
    for (const HighwayData::Track* track : {&data.story_track, &data.arcade_track})
        for (const HighwayData::Piece& piece : track->pieces) used.insert(piece.piece);
    static_mesh_ = true;
    for (const int number : used){
        if (number <= 0 || number >= static_cast<int>(exe_.pieces.size())) continue;
        const std::string& name = exe_.pieces[number];
        // The name of the first piece fills the places of the table that have none.
        if (name == exe_.pieces[0]) continue;
        if (!boost::filesystem::exists(TempDir() + name + ".rsd")){
            std::cerr << "[ERROR] The scenery " << name << " is not in the archive of the chase" << std::endl;
            continue;
        }
        // A model of one bone holds the piece, so it is converted as any other.
        const std::string model = "piece_" + name + ".hrc";
        {
            std::ofstream hrc(TempDir() + model);
            hrc << ":HEADER_BLOCK 2\n:SKELETON piece_" << name << "\n:BONES 1\n\npiece\nroot\n0\n1 " << name << "\n";
        }
        ConvertModel(model);
        // Pieces can share the name of a material with different textures, which are made with the RSD file.
        VGears::RSDFileManager& rsd = VGears::RSDFileManager::getSingleton();
        if (rsd.resourceExists(name + ".rsd", "FFVII")) rsd.remove(name + ".rsd", "FFVII");
    }
    static_mesh_ = false;
}

void HighwayModelInstaller::ConvertRoadTextures(){
    for (const std::vector<std::string>* textures : {&exe_.asphalt, &exe_.barriers}){
        for (const std::string& name : *textures){
            try{
                TexFile(TempDir() + name + ".tex").SavePng(ModelsDir() + OutputPrefix() + "road_" + name + ".png", 0);
            }
            catch (const std::exception& ex){
                std::cerr << "[ERROR] Texture export failed for " << name << ".tex: " << ex.what() << std::endl;
            }
        }
    }
}

std::string HighwayModelInstaller::ConvertHud(const HighwayHud::Hud& hud){
    std::map<std::string, std::pair<int, int>> sizes;
    for (const std::vector<std::string>* textures : {&hud.story_textures, &hud.arcade_textures}){
        for (const std::string& name : *textures){
            if (sizes.count(name) > 0) continue;
            try{
                TexFile texture(TempDir() + name + ".tex");
                texture.SavePng(data_dir_ + "ui/images/highway/" + name + ".png", 0);
                sizes[name] = {static_cast<int>(texture.GetWidth()), static_cast<int>(texture.GetHeight())};
            }
            catch (const std::exception& ex){
                std::cerr << "[ERROR] Texture export failed for " << name << ".tex: " << ex.what() << std::endl;
            }
        }
    }
    return HighwayHud::ToLua(hud, sizes, "highway/");
}

void HighwayModelInstaller::PrepareMesh(const Ogre::MeshPtr& mesh) const{
    if (!static_mesh_) return;
    mesh->setSkeletonName("");
    mesh->clearBoneAssignments();
    for (unsigned short i = 0; i < mesh->getNumSubMeshes(); ++ i) mesh->getSubMesh(i)->clearBoneAssignments();
}

bool HighwayModelInstaller::IsModel(const std::string& file_name) const{
    return file_name.size() > 4 && file_name.compare(file_name.size() - 4, 4, ".hrc") == 0;
}

std::string HighwayModelInstaller::TempDir() const{return output_dir_ + "temp/minigame_models/";}

std::string HighwayModelInstaller::ModelsDir() const{return data_dir_ + "minigame/highway/";}

void HighwayModelInstaller::AddAnimations(
  const std::string& model_name, Ogre::SkeletonPtr& skeleton
) const{
    for (const HighwayExe::Model& model : exe_.models){
        if (model.name != model_name) continue;
        for (const std::string& animation : model.animations)
            AddAnimation(model_name, animation, skeleton);
    }
}
