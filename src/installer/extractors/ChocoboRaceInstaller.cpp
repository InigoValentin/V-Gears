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
#include <set>
#include <sstream>
#include <Ogre.h>
#include <OgreMaterialSerializer.h>
#include <OgreMeshSerializer.h>
#include "common/ManualObject.h"
#include "installer/extractors/ChocoboRaceInstaller.h"
#include <boost/filesystem.hpp>
#include "installer/formats/TexFile.h"

namespace{

    const char* const COLOUR_MATERIAL = "chocobo/colour";
    const char* const TRACK_NAMES[2] = {"long", "short"};
    const char* const WAT_NAME = "chocobo.wat";
    const char* const SCENERY_MATERIAL = "chocobo/scenery/";

    std::string SceneryFile(const std::string& name){return "chocobo_scenery_" + name + ".png";}
}

ChocoboRaceInstaller::ChocoboRaceInstaller(const std::string& data_dir): data_dir_(data_dir){}

std::string ChocoboRaceInstaller::OutputDir() const{return data_dir_ + "minigame/chocobo/";}

void ChocoboRaceInstaller::Install(WorldArchive& archive, const ChocoboExe::Tables& exe, const std::vector<ChocoboHud::Hud>* huds){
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
        // The polygons come from the PlayStation, which draws both sides of them, and many are wound the wrong way
        // for the camera (the inside of the tunnels).
        pass->setCullingMode(Ogre::CULL_NONE);
        for (int i = 0; i < 2; ++ i){
            WriteMesh(tracks[i].polygons, std::string("chocobo_") + TRACK_NAMES[i]);
            WriteMesh(tracks[i].dome, std::string("chocobo_") + TRACK_NAMES[i] + "_sky");
        }
        Ogre::MaterialSerializer serializer;
        serializer.queueForExport(material);
        // The objects of the scenery are images that face the camera, with the black of the original as hole.
        std::vector<Ogre::MaterialPtr> scenery = ConvertScenery(archive, exe);
        for (const Ogre::MaterialPtr& image : scenery) serializer.queueForExport(image);
        serializer.exportQueued(OutputDir() + "chocobo.material");
        manager.remove(material);
        for (const Ogre::MaterialPtr& image : scenery) manager.remove(image);
        std::ofstream script(OutputDir() + "chocobo.lua");
        script << ToLua(tracks, exe);
        if (huds != nullptr){
            // The pictures of each class; the race takes the ones of its class (Chocobo.play sets ChocoboData.hud).
            script << "ChocoboData.huds = " << ConvertHuds(archive, *huds) << "\nChocoboData.hud = ChocoboData.huds[1]\n";
        }
        if (!script) std::cerr << "[ERROR] Could not write chocobo.lua" << std::endl;
    }
    catch (const std::exception& ex){
        std::cerr << "[ERROR] Converting the chocobo race: " << ex.what() << std::endl;
    }
}

std::string ChocoboRaceInstaller::ConvertHuds(WorldArchive& archive, const std::vector<ChocoboHud::Hud>& huds) const{
    const std::string images = data_dir_ + "ui/images/chocobo/";
    boost::filesystem::create_directories(images);
    std::map<std::string, std::pair<int, int>> sizes;
    for (const ChocoboHud::Hud& hud : huds){
        for (const auto& slot : hud.textures){
            const std::string& name = slot.second;
            // The classes share some of their textures.
            if (sizes.count(name) > 0) continue;
            for (const VGears::LGPArchive::FileEntry& entry : archive.Entries()){
                if (WorldArchive::LowerName(entry) != name + ".tex" || !archive.Contains(entry)) continue;
                try{
                    TexFile texture(archive.Open(entry));
                    texture.ApplyColourKey();
                    texture.SavePng(images + name + ".png", 0);
                    // The other palettes, which the pictures pick by number: the heads of the racers have a colour each.
                    for (unsigned int palette = 1; palette < texture.GetPaletteCount(); ++ palette)
                        texture.SavePng(images + name + "_" + std::to_string(palette) + ".png", palette);
                    sizes[name] = {static_cast<int>(texture.GetWidth()), static_cast<int>(texture.GetHeight())};
                }
                catch (const std::exception& ex){
                    std::cerr << "[ERROR] Chocobo race picture " << name << ": " << ex.what() << std::endl;
                }
            }
        }
    }
    // The rectangles of one colour (the dots of the map, the bar of the stamina) are a white pixel with a colour.
    Ogre::Image plain(Ogre::PF_R8G8B8A8_UINT, 2, 2);
    plain.setTo(Ogre::ColourValue::White);
    plain.save(images + "plain.png");
    std::string result = "{\n";
    for (const ChocoboHud::Hud& hud : huds) result += "    " + ChocoboHud::ToLua(hud, sizes, "chocobo/") + ",\n";
    return result + "}";
}

std::vector<Ogre::MaterialPtr> ChocoboRaceInstaller::ConvertScenery(WorldArchive& archive, const ChocoboExe::Tables& exe) const{
    std::vector<Ogre::MaterialPtr> materials;
    Ogre::MaterialManager& manager = Ogre::MaterialManager::getSingleton();
    std::set<std::string> done;
    for (const ChocoboExe::Scenery& scenery : exe.scenery){
        for (const std::string& name : scenery.images){
            if (!done.insert(name).second) continue;
            bool found = false;
            for (const VGears::LGPArchive::FileEntry& entry : archive.Entries()){
                if (WorldArchive::LowerName(entry) != name + ".tex" || !archive.Contains(entry)) continue;
                try{
                    TexFile texture(archive.Open(entry));
                    texture.SavePng(OutputDir() + SceneryFile(name), 0);
                    found = true;
                }
                catch (const std::exception& ex){
                    std::cerr << "[ERROR] Chocobo race image " << name << ": " << ex.what() << std::endl;
                }
            }
            if (!found) continue;
            const std::string material_name = SCENERY_MATERIAL + name;
            if (manager.resourceExists(material_name, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME))
                manager.remove(material_name, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
            Ogre::MaterialPtr material = manager.create(
              material_name, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME
            );
            Ogre::Pass* pass = material->getTechnique(0)->getPass(0);
            pass->setLightingEnabled(false);
            pass->setCullingMode(Ogre::CULL_NONE);
            pass->setAlphaRejectFunction(Ogre::CMPF_GREATER);
            pass->setAlphaRejectValue(0);
            Ogre::TextureUnitState* unit = pass->createTextureUnitState();
            unit->setTextureName(SceneryFile(name));
            unit->setNumMipmaps(0);
            materials.push_back(material);
        }
    }
    return materials;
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
                // The file has y up, as the camera of the race adds its height to the ground, and z away from the viewer; the
                // engine has z to the viewer.
                manual.position(Ogre::Vector3(vertex[0], vertex[1], -vertex[2]));
                const auto& colour = polygon.colours[order[i]];
                manual.colour(Ogre::ColourValue(colour[0] / 255.0f, colour[1] / 255.0f, colour[2] / 255.0f));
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

std::string ChocoboRaceInstaller::ToLua(const std::array<ChocoboTrack::Track, 2>& tracks, const ChocoboExe::Tables& exe){
    std::ostringstream out;
    out << "-- The tracks of the chocobo race, from chocobo.wat and ff7.exe. The guides are the left and the right\n"
        << "-- side of the track at each place, as {x, y, z} of the file (y down); lane is the lane that the computer\n"
        << "-- racers of each skill level prefer, speed the change of their speed (1024ths), event and terrain what the\n"
        << "-- guide does when it is passed and which terrain bits slow the racers down.\n"
        << "ChocoboData = ChocoboData or {}\n"
        << "ChocoboData.camera_fov = " << (exe.valid ? exe.camera_fov : 0.0f) << "\n"
        << "ChocoboData.camera = {height = " << exe.camera_height << ", look = " << exe.camera_look << ", shift = " << exe.camera_shift << "}\n"
        << "ChocoboData.tracks = {\n";
    for (int i = 0; i < 2; ++ i){
        const ChocoboTrack::Track& track = tracks[i];
        out << "    " << TRACK_NAMES[i] << " = {\n";
        if (exe.valid) out << "        sprint_guide = " << exe.sprint_guide[i] << ",\n";
        out << "        guides = {\n";
        for (size_t g = 0; g < track.guides.size(); ++ g){
            const ChocoboTrack::Guide& guide = track.guides[g];
            out << "            {left = {" << guide.left[0] << ", " << guide.left[1] << ", " << guide.left[2]
                << "}, right = {" << guide.right[0] << ", " << guide.right[1] << ", " << guide.right[2] << "}";
            if (g < track.lanes.size()){
                const auto& lane = track.lanes[g];
                out << ", lane = {" << int(lane[0]) << ", " << int(lane[1]) << ", " << int(lane[2]) << ", "
                    << int(lane[3]) << "}, speed = {" << int(static_cast<int8_t>(lane[4])) << ", "
                    << int(static_cast<int8_t>(lane[5])) << ", " << int(static_cast<int8_t>(lane[6])) << ", "
                    << int(static_cast<int8_t>(lane[7])) << "}";
            }
            out << ", event = " << int(guide.extra[0]) << ", terrain = " << int(guide.extra[3]) << "},\n";
        }
        out << "        },\n";
        const ChocoboExe::Scenery& scenery = exe.scenery[i];
        if (!scenery.images.empty()){
            out << "        -- The objects of the scenery: x, y, z, width, height (negative if turned) and the image.\n"
                << "        sprites = {\n";
            for (size_t k = 0; k < track.sprites.size() && k < scenery.image_of.size(); ++ k){
                const ChocoboTrack::Sprite& sprite = track.sprites[k];
                out << "            {" << sprite.position[0] << ", " << sprite.position[1] << ", " << sprite.position[2]
                    << ", " << sprite.width << ", " << sprite.height << ", \"" << scenery.images[scenery.image_of[k]]
                    << "\"},\n";
            }
            out << "        },\n";
        }
        out << "    },\n";
    }
    out << "}\n";
    if (exe.valid){
        out << "-- The stats of the computer racers of each class of race: the dash speed and the run speed, base and\n"
            << "-- random range.\n"
            << "ChocoboData.classes = {\n";
        for (const ChocoboExe::ClassStats& stats : exe.classes)
            out << "    {dash = {" << stats.dash_base << ", " << stats.dash_range << "}, run = {" << stats.run_base
                << ", " << stats.run_range << "}},\n";
        out << "}\n";
        // The colour of each type of racer: the grey of the chocobo is tinted with it (red, green, blue, 0 to 1).
        out << "-- The tint of each of the 4 types of racer (red, green, blue), as the game gives it to the model.\n"
            << "ChocoboData.tints = {\n";
        for (const ChocoboExe::Tint& tint : exe.tints)
            out << "    {" << tint.red / exe.tint_divisor << ", " << tint.green / exe.tint_divisor << ", "
                << tint.blue / exe.tint_divisor << "},\n";
        out << "}\n";
        // The tint of the model of each racer, by its place, and of the model of the player by the colour of its chocobo.
        const auto write_tints = [&out, &exe](const char* comment, const char* name, const std::vector<ChocoboExe::Tint>& tints){
            out << comment << name << " = {\n";
            for (const ChocoboExe::Tint& tint : tints)
                out << "    {" << tint.red / exe.tint_divisor << ", " << tint.green / exe.tint_divisor << ", "
                    << tint.blue / exe.tint_divisor << "},\n";
            out << "}\n";
        };
        write_tints(
          "-- The tint of the model of each of the 6 racers (red, green, blue, -1 to 1), added to its colours.\nChocoboData.",
          "racer_tints", exe.racer_tints
        );
        write_tints(
          "-- The tint of the model of the player for the colour of its chocobo: yellow, green, blue, black and gold.\nChocoboData.",
          "player_tints", exe.player_tints
        );
        // The board of prizes (see Chocobo.make_board).
        const ChocoboExe::Board& board = exe.board;
        out << "-- The board of prizes: the table of each class of race (prize, late, special), the cell of each pair of\n"
            << "-- racers, the number of each prize for the fields, the cost of 0 to 3 marks, the progress of the story\n"
            << "-- the late prizes need and the names of the computer racers.\n"
            << "ChocoboData.board = {\n    late_progress = " << board.late_progress << ",\n    tables = {\n";
        for (const std::vector<ChocoboExe::PrizeEntry>& table : board.prize_tables){
            out << "        {";
            for (const ChocoboExe::PrizeEntry& entry : table)
                out << "{" << entry.id << ", " << (entry.late ? "true" : "false") << ", " << (entry.special ? "true" : "false") << "}, ";
            out << "},\n";
        }
        out << "    },\n    pairs = {";
        for (const ChocoboExe::PairCell& cell : board.pair_cells)
            out << "{" << cell.first << ", " << cell.second << ", " << cell.row << ", " << cell.column << "}, ";
        out << "},\n    prizes = {";
        for (const int number : board.prize_numbers) out << number << ", ";
        out << "},\n    costs = {";
        for (const std::array<int, 4>& cost : board.costs)
            out << "{" << cost[0] << ", " << cost[1] << ", " << cost[2] << ", " << cost[3] << "}, ";
        out << "},\n    names = {";
        for (const std::string& name : board.names) out << "\"" << name << "\", ";
        out << "},\n}\n";
        // The models and their animations, in the order of the code. The first model is the chocobo and its
        // animations are run, turbo, win, draw, lose and tired; the second and third are riders with the same.
        out << "-- The models of the race and their animations, in the order of the table of the code.\n"
            << "ChocoboData.models = {\n";
        for (const ChocoboExe::Model& model : exe.models){
            out << "    {name = \"" << model.name << "\", animations = {";
            for (size_t i = 0; i < model.animations.size(); ++ i) out << (i > 0 ? ", " : "") << "\"" << model.animations[i] << "\"";
            out << "}},\n";
        }
        out << "}\n";
    }
    return out.str();
}
