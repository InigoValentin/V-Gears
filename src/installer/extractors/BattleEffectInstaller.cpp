/*
 * V-Gears
 * Copyright (C) 2022 V-Gears Team
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <Ogre.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <list>
#include <map>
#include <set>
#include <cctype>
#include <algorithm>
#include <boost/filesystem.hpp>
#include <OgreMesh.h>
#include "installer/effects/EffectRecorder.h"
#include "installer/effects/RecordedEffects.h"
#include "installer/effects/SpriteFile.h"
#include "installer/tables/BattleCameraScripts.h"
#include "installer/tables/ExeEffectCameras.h"
#include "installer/tables/ExeEffectMeshes.h"
#include "installer/formats/TexFile.h"
#include "formats/model/HRCFileManager.h"
#include "installer/extractors/BattleEffectInstaller.h"

namespace{

/**
 * Makes a name that is safe to use in files and Ogre resources: lower case letters, numbers and
 * underscores.
 */
std::string EffectSafeName(std::string name){
    for (char& c : name){
        c = std::tolower(static_cast<unsigned char>(c));
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_') c = '_';
    }
    return name;
}

/**
 * Gets the name without the extension, in lower case.
 */
std::string EffectStem(const std::string& file_name){
    std::string stem = file_name.substr(0, file_name.find_last_of('.'));
    std::transform(stem.begin(), stem.end(), stem.begin(), [](unsigned char c){return std::tolower(c);});
    return stem;
}

/**
 * Gets the name of a texture in a rsd file, without the extension, in lower case.
 */
std::string EffectRsdValue(const std::string& line){
    size_t equal = line.find('=');
    if (equal == std::string::npos) return "";
    std::string value = line.substr(equal + 1);
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back()))) value.pop_back();
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front()))) value.erase(0, 1);
    return EffectStem(value);
}

/**
 * Gets the contents of a file.
 */
std::vector<uint8_t> EffectBytes(File& file){
    file.SetOffset(0);
    std::vector<uint8_t> bytes(file.GetFileSize());
    for (uint8_t& byte : bytes) byte = file.readU8();
    return bytes;
}

/**
 * The files of the recorded effects, from magic.lgp.
 */
class LgpEffectAssets : public EffectAssets{

    public:

        /**
         * @param[in] files The files of magic.lgp.
         * @param[in] disk_image The disk, for the textures that are out of the archive.
         * @param[in] image_dir The directory of the battle images.
         */
        LgpEffectAssets(std::vector<LgpEntry>& files, DiskImage& disk_image, const std::string& image_dir):
          files_(files), disk_image_(disk_image), image_dir_(image_dir)
        {}

        std::vector<uint8_t> ReadFile(const std::string& folder, const std::string& name) override{
            std::string extension = name.substr(name.find_last_of('.') + 1);
            std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c){
                return std::tolower(c);
            });
            // Some files have other names in the archive than in the game.
            if (extension == "spt") extension = "s";
            else if (extension == "ply") extension = "p";
            return EffectBytes(Find(folder, EffectStem(name) + "." + extension).file);
        }

        Texture ReadTexture(const std::string& folder, const std::string& name) override{
            const TexFile tex = Open(Find(folder, EffectStem(name) + ".tex"));
            return {tex.GetWidth(), tex.GetHeight(), tex.GetPaletteCount(), tex.GetPaletteRow()};
        }

        std::string SaveImage(const std::string& folder, const std::string& name, unsigned int palette) override{
            LgpEntry& entry = Find(folder, EffectStem(name) + ".tex");
            // The name has the folder of the file, as different folders have files with the same name.
            std::string key = entry.folder.empty() ? "common" : entry.folder;
            if (key.compare(0, PREFIX.size(), PREFIX) == 0) key = key.substr(PREFIX.size());
            const std::string image = "battle_fx/" + EffectSafeName(key) + "_" + EffectSafeName(EffectStem(name))
              + "_p" + std::to_string(palette) + ".png";
            Open(entry).SavePng(image_dir_ + image, palette);
            if (!boost::filesystem::exists(image_dir_ + image))
                throw std::runtime_error("Can't save the image " + image + ".");
            return image;
        }

    private:

        /**
         * Folder of the effects in the archive.
         */
        const std::string PREFIX = "ff7/data/battle/";

        /**
         * Finds a file in the folder of the effect, or in the root of the archive.
         */
        LgpEntry& Find(const std::string& folder, const std::string& name){
            std::string lower = folder;
            std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c){return std::tolower(c);});
            LgpEntry* root = nullptr;
            for (LgpEntry& entry : files_){
                std::string entry_name = entry.name;
                std::transform(entry_name.begin(), entry_name.end(), entry_name.begin(), [](unsigned char c){
                    return std::tolower(c);
                });
                if (entry_name != name) continue;
                if (entry.folder == PREFIX + lower) return entry;
                if (entry.folder.empty()) root = &entry;
            }
            if (root != nullptr) return *root;
            // The textures shared by the effects are files of the disk, next to the archive.
            for (LgpEntry& entry : disk_files_) if (entry.name == name) return entry;
            const auto path = disk_image_.filePath("data/battle/" + name);
            if (path == nullptr) throw std::runtime_error("The file " + name + " is not in magic.lgp.");
            disk_files_.push_back({File(*path), name, ""});
            return disk_files_.back();
        }

        TexFile Open(LgpEntry& entry){
            // The reader doesn't report invalid files.
            const std::vector<uint8_t> bytes = EffectBytes(entry.file);
            if (bytes.size() < 236 || bytes[0] != 1) throw std::runtime_error("Invalid texture " + entry.name + ".");
            return TexFile(entry.file);
        }

        std::vector<LgpEntry>& files_;

        DiskImage& disk_image_;

        /** The files read from the disk. A list, so they stay where they are. */
        std::list<LgpEntry> disk_files_;

        std::string image_dir_;
};

}

BattleEffectInstaller::BattleEffectInstaller(
  DiskImage& disk_image, const std::string& output_dir, Ogre::ResourceGroupManager* res_mgr,
  BattleMeshExporter& exporter, std::vector<LgpEntry>& files
):
  disk_image_(disk_image), output_dir_(output_dir), data_dir_(output_dir + "game/"),
  res_mgr_(res_mgr), exporter_(exporter), files_(files)
{}

unsigned int BattleEffectInstaller::InitializeEffectModels(){
    effect_models_.clear();
    next_effect_to_convert_ = 0;
    const std::string dir = output_dir_ + "temp/effects/";
    // Index the files by folder and name.
    std::map<std::pair<std::string, std::string>, size_t> index;
    for (size_t f = 0; f < files_.size(); f ++){
        std::string name = files_[f].name;
        std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c){return std::tolower(c);});
        index[{files_[f].folder, name}] = f;
    }
    // Folder key: the effect folder, "common" for the root.
    auto key_of = [](const std::string& folder){
        if (folder.empty()) return std::string("common");
        std::string key = folder;
        const std::string prefix = "ff7/data/battle/";
        if (key.compare(0, prefix.size(), prefix) == 0) key = key.substr(prefix.size());
        return EffectSafeName(key);
    };
    // Finds a file in the folder of the model, or in the archive root.
    auto find = [&](const std::string& folder, const std::string& name, std::string& found_folder){
        auto it = index.find({folder, name});
        if (it != index.end()){found_folder = folder; return it->second;}
        it = index.find({"", name});
        if (it != index.end()){found_folder = ""; return it->second;}
        return static_cast<size_t>(-1);
    };
    // The folders that have each file, for the textures of the models of the root.
    std::map<std::string, std::vector<std::string>> texture_folders;
    for (const auto& entry : index) if (!entry.first.first.empty()) texture_folders[entry.first.second].push_back(entry.first.first);
    std::set<std::string> written;
    auto write = [&](size_t f, const std::string& name){
        if (written.insert(name).second) files_[f].file.WriteFile(dir + name);
    };
    for (size_t f = 0; f < files_.size(); f ++){
        std::string rsd_name = files_[f].name;
        if (rsd_name.size() < 4 || EffectSafeName(rsd_name.substr(rsd_name.size() - 4)) != "_rsd") continue;
        const std::string& folder = files_[f].folder;
        // Parse the rsd.
        File& rsd_file = files_[f].file;
        rsd_file.SetOffset(0);
        std::string content;
        for (size_t b = 0; b < rsd_file.GetFileSize(); b ++) content += static_cast<char>(rsd_file.readU8());
        std::string ply;
        std::vector<std::string> tex;
        std::istringstream lines(content);
        std::string line;
        while (std::getline(lines, line)){
            std::string upper = line;
            std::transform(upper.begin(), upper.end(), upper.begin(), [](unsigned char c){return std::toupper(c);});
            if (upper.compare(0, 4, "PLY=") == 0) ply = EffectRsdValue(line);
            else if (upper.compare(0, 4, "TEX[") == 0) tex.push_back(EffectRsdValue(line));
        }
        if (ply.empty()) continue;
        std::string p_folder;
        size_t p_index = find(folder, ply + ".p", p_folder);
        if (p_index == static_cast<size_t>(-1)) continue;
        const std::string p_name = key_of(p_folder) + "_" + EffectSafeName(ply) + ".p";
        write(p_index, p_name);
        const std::string stem = EffectSafeName(EffectStem(rsd_name));
        // Tells if a texture is in a folder, or in the archive root.
        const auto has_texture = [&](const std::string& texture_folder, const std::string& t){
            std::string found;
            return find(texture_folder, t + ".tex", found) != static_cast<size_t>(-1);
        };
        // Writes a model with the textures of a folder. The textures keep their place in the list, so the
        // polygons get the texture they use even if one is missing.
        const auto add_model = [&](const std::string& name, const std::string& texture_folder){
            EffectModel model;
            model.name = name;
            std::string rsd = "@RSD940102\nPLY=" + p_name.substr(0, p_name.size() - 2) + ".PLY\n";
            rsd += "MAT=" + model.name + ".MAT\nGRP=" + model.name + ".GRP\n";
            std::vector<std::string> tex_names;
            for (const std::string& t : tex){
                std::string t_folder;
                const size_t t_index = find(texture_folder, t + ".tex", t_folder);
                if (t_index == static_cast<size_t>(-1)){
                    std::cerr << "[WARNING] The texture " << t << " of the effect model " << model.name
                      << " is not in magic.lgp." << std::endl;
                    tex_names.push_back(key_of(texture_folder) + "_" + EffectSafeName(t) + ".tex");
                    continue;
                }
                const std::string t_name = key_of(t_folder) + "_" + EffectSafeName(t) + ".tex";
                write(t_index, t_name);
                tex_names.push_back(t_name);
            }
            rsd += "NTEX=" + std::to_string(tex_names.size()) + "\n";
            for (size_t t = 0; t < tex_names.size(); t ++){
                rsd += "TEX[" + std::to_string(t) + "]=" + tex_names[t].substr(0, tex_names[t].size() - 4) + ".TIM\n";
            }
            model.textures = tex_names;
            std::ofstream(dir + model.name + ".rsd") << rsd;
            // A model with a single bone, with the mesh.
            std::ofstream(dir + model.name + ".hrc")
              << ":HEADER_BLOCK 2\n:SKELETON " << model.name << "\n:BONES 1\n\nbone0\nroot\n0.000000\n1 "
              << model.name << "\n\n";
            effect_models_.push_back(model);
        };
        bool complete = true;
        for (const std::string& t : tex) complete = complete && has_texture(folder, t);
        // The models of the archive root are shared by several effects, and each effect has its own version of
        // their textures in its folder (exp_1.tex is in five, all different). There is a model for each folder
        // that has all of them, named after the folder like the models of the folders.
        std::vector<std::string> variants;
        if (!complete && folder.empty()){
            std::set<std::string> candidates;
            for (const std::string& t : tex){
                const auto found = texture_folders.find(t + ".tex");
                if (found != texture_folders.end()) candidates.insert(found->second.begin(), found->second.end());
            }
            for (const std::string& candidate : candidates){
                bool all = true;
                for (const std::string& t : tex) all = all && has_texture(candidate, t);
                if (all) variants.push_back(candidate);
            }
        }
        if (variants.empty()) add_model(key_of(folder) + "_" + stem, folder);
        else for (const std::string& variant : variants) add_model(key_of(variant) + "_" + stem, variant);
    }
    ReloadModelResources(res_mgr_, dir);
    return effect_models_.size();
}

unsigned int BattleEffectInstaller::ConvertEffectModel(){
    if (next_effect_to_convert_ >= effect_models_.size()) return effect_models_.size();
    EffectModel& model = effect_models_[next_effect_to_convert_];
    try{
        VGears::HRCFileManager::GetSingleton().load(model.name + ".hrc", "FFVII");
        Ogre::MeshPtr mesh(Ogre::MeshManager::getSingleton().load(model.name + ".mesh", "FFVII"));
        exporter_.Export("effects/", mesh);
        for (const std::string& texture : model.textures){
            const std::string path = data_dir_ + "battle/models/effects/"
              + texture.substr(0, texture.size() - 4) + ".png";
            if (boost::filesystem::exists(path)) continue;
            // A texture that is not in magic.lgp is already reported.
            if (!boost::filesystem::exists(output_dir_ + "temp/effects/" + texture)) continue;
            try{
                TexFile tex(output_dir_ + "temp/effects/" + texture);
                tex.SavePng(path);
            }
            catch (const std::exception& ex){
                // Many of the original textures are dummies.
                std::cerr << "[WARNING] Error converting effect texture " << texture << ": " << ex.what() << std::endl;
            }
        }
        model.converted = true;
    }
    catch (const Ogre::Exception& ex){
        std::cerr << "[WARNING] Could not convert effect model " << model.name << ": " << ex.what() << std::endl;
    }
    catch (const std::exception& ex){
        std::cerr << "[WARNING] Could not convert effect model " << model.name << ": " << ex.what() << std::endl;
    }
    next_effect_to_convert_ ++;
    return next_effect_to_convert_;
}

void BattleEffectInstaller::WriteEffectModels(){
    std::ofstream file(data_dir_ + "battle/effects/effects.lua");
    file << "-- Meshes of the battle effects, extracted from magic.lgp. Names are the folder of the effect\n"
         << "-- and the original file, for example magic_faira_1. Meshes are in game/battle/models/effects.\n"
         << "Game.EffectModels = {\n";
    for (const EffectModel& model : effect_models_){
        if (model.converted) file << "    \"" << model.name << "\",\n";
    }
    file << "}\n";
    WriteEffectSprites();
    WriteEffectCameras();
    WriteEffectMeshes();
    WriteBattleCameras();
    WriteRecordedEffects();
}

void BattleEffectInstaller::WriteRecordedEffects(){
    const std::string dir = data_dir_ + "battle/effects/magic/";
    // The ones of a previous installation could be of spells that aren't recorded now.
    boost::filesystem::remove_all(dir);
    auto exe_path = disk_image_.filePath("ff7.exe");
    if (exe_path == nullptr){
        std::cerr << "[WARNING] Can't record the battle effects: there is no ff7.exe." << std::endl;
        return;
    }
    boost::filesystem::create_directories(dir);
    boost::filesystem::create_directories(data_dir_ + "battle/images/battle_fx/");
    LgpEffectAssets assets(files_, disk_image_, data_dir_ + "battle/images/");
    const std::string summon_dir = data_dir_ + "battle/effects/summon/";
    boost::filesystem::remove_all(summon_dir);
    boost::filesystem::create_directories(summon_dir);
    try{
        const ExeImage exe(*exe_path);
        const EffectRecorder recorder(exe, [&](const std::string& folder, const std::string& name){
            return assets.ReadFile(folder, name);
        });
        for (unsigned int effect : EffectRecorder::GetSupportedEffects()){
            WriteRecordedEffect(
              dir, "magic effect", effect, assets, [&](){return recorder.RecordMagic(effect);}
            );
        }
        for (unsigned int effect : EffectRecorder::GetSupportedSummons()){
            WriteRecordedEffect(
              summon_dir, "summon effect", effect, assets, [&](){return recorder.RecordSummon(effect);}
            );
        }
    }
    catch (const std::exception& ex){
        std::cerr << "[WARNING] Can't record the battle effects: " << ex.what() << std::endl;
    }
}

void BattleEffectInstaller::WriteRecordedEffect(
  const std::string& dir, const std::string& kind, unsigned int effect, EffectAssets& assets,
  const std::function<Recording()>& record
){
    // An effect that fails doesn't stop the others.
    try{
        // It's written once it's complete, so a failure doesn't leave half a file.
        std::ostringstream text;
        RecordedEffects::WriteHeader(text);
        const Recording recording = record();
        if (recording.approximate > 0 || recording.left_out > 0){
            std::cout << "The " << kind << " " << effect << " isn't exact: " << recording.approximate
              << " places are approximate and " << recording.left_out << " shapes are left out." << std::endl;
        }
        RecordedEffects::WriteEffect(text, recording, assets);
        std::ofstream file(dir + std::to_string(effect) + ".lua");
        file << text.str();
        file.close();
        if (!file) throw std::runtime_error("Can't write its file.");
    }
    catch (const std::exception& ex){
        std::cerr << "[WARNING] Can't record the " << kind << " " << effect << ": " << ex.what() << std::endl;
    }
}

void BattleEffectInstaller::WriteBattleCameras(){
    // The scripts of the cameras of the battles (see BattleCameraScripts.h).
    std::map<int, BattleCameraScripts::Set> sets;
    for (int i = 0; i < 3; ++ i){
        const std::string name = "data/battle/camdat" + std::to_string(i) + ".bin";
        auto path = disk_image_.filePath(name);
        BattleCameraScripts::Set set;
        if (path != nullptr && BattleCameraScripts::ReadFile(*path, set)) sets[i] = set;
        else std::cerr << "[WARNING] Can't read " << name << "." << std::endl;
    }
    std::ofstream file(data_dir_ + "battle/battle_cameras.lua");
    BattleCameraScripts::WriteLua(file, sets);
    // The ones of the start of the battles are in the executable.
    BattleCameraScripts::Set intro;
    auto exe_path = disk_image_.filePath("ff7.exe");
    if (exe_path != nullptr && BattleCameraScripts::ReadIntro(*exe_path, intro)){
        BattleCameraScripts::WriteIntroLua(file, intro);
    }
    else std::cerr << "[WARNING] Can't read the cameras of the start of the battles from ff7.exe." << std::endl;
}

void BattleEffectInstaller::WriteEffectMeshes(){
    // The meshes of the effects that are in the data of ff7.exe, like the ground of Ifrit and the
    // mountain of Ramuh (see ExeEffectMeshes.h). Names are the address of the block in the executable.
    std::map<uint32_t, ExeEffectMeshes::Mesh> meshes;
    auto exe_path = disk_image_.filePath("ff7.exe");
    if (exe_path == nullptr || !ExeEffectMeshes::Extract(*exe_path, meshes)){
        std::cerr << "[WARNING] Can't read the meshes of the effects from ff7.exe." << std::endl;
    }
    std::ofstream file(data_dir_ + "battle/effects/effect_meshes.lua");
    ExeEffectMeshes::WriteLua(file, meshes);
}

void BattleEffectInstaller::WriteEffectCameras(){
    // The scripts of the cameras are in the data of ff7.exe, and are found from the code that
    // uses them. Names are the address of the script in memory.
    std::map<uint32_t, std::vector<int16_t>> scripts;
    auto exe_path = disk_image_.filePath("ff7.exe");
    if (exe_path == nullptr || !ExeEffectCameras::Extract(*exe_path, scripts)){
        std::cerr << "[WARNING] Can't read the camera scripts of the effects from ff7.exe." << std::endl;
    }
    std::ofstream file(data_dir_ + "battle/effects/effect_cameras.lua");
    file << "-- Camera scripts of the battle effects, read from ff7.exe. Game.EffectCameras[name] is a list\n"
         << "-- of 16 bit words, with the address of the script in the executable as the name (like\n"
         << "-- 0x8ae268). See engine/scripts/battle/effect_camera.lua for the format.\n"
         << "Game.EffectCameras = Game.EffectCameras or {}\n";
    for (const auto& script : scripts){
        file << "Game.EffectCameras[\"0x" << std::hex << script.first << std::dec << "\"] = {";
        for (size_t i = 0; i < script.second.size(); ++ i){
            if (i % 16 == 0) file << "\n    ";
            file << script.second[i] << ", ";
        }
        file << "\n}\n";
    }
}

void BattleEffectInstaller::WriteEffectSprites(){
    // The sprite files (.s) are lists of frames, and every frame a list of quads of a sprite sheet (see
    // the layout below). They are written twice: all the quads one after the other (the first format,
    // used by the Cure effect) and the frames with their quads (effect_animations.lua).
    // Textures are converted too, with the name of the effect folder as a prefix (common_ for the
    // archive root), to battle/images/battle_fx, so they can be used as images of sprites.
    const std::string key_prefix = "ff7/data/battle/";
    auto key_of = [&](std::string folder){
        if (folder.empty()) return std::string("common");
        if (folder.compare(0, key_prefix.size(), key_prefix) == 0) folder = folder.substr(key_prefix.size());
        return EffectSafeName(folder);
    };
    std::ofstream file(data_dir_ + "battle/effects/effect_sprites.lua");
    file << "-- Frames of the sprite files of magic.lgp. Game.EffectSprites[name] is a list of frames with\n"
         << "-- the position (u, v) and size (w, h) in the texture, in pixels, the offset to draw it\n"
         << "-- (ox, oy) and the flags. The names are the folder and the file, like common_iyashi.\n"
         << "-- Textures are in game/battle/images/battle_fx, like common_iyashi00.png.\n"
         << "Game.EffectSprites = Game.EffectSprites or {}\n";
    // (The list has the quads of all the frames in order, with the position of the corner as ox, oy.)
    std::ofstream animations(data_dir_ + "battle/effects/effect_animations.lua");
    animations << "-- Frames of the sprite files (.SPT) of magic.lgp. Game.EffectAnimations[name] is a list of frames and\n"
               << "-- every frame a list of quads: {x, y, u, v, w, h}, with the position of the corner and the size of the\n"
               << "-- quad in units of 8 of the effect, and the place in the texture in pixels. The names are the folder\n"
               << "-- and the file, like common_houden_2.\n"
               << "Game.EffectAnimations = Game.EffectAnimations or {}\n";
    const std::string dir = output_dir_ + "temp/effects/";
    boost::filesystem::create_directories(data_dir_ + "battle/images/battle_fx/");
    for (size_t f = 0; f < files_.size(); f ++){
        const std::string& name = files_[f].name;
        if (name.size() < 3) continue;
        std::string ext = name.substr(name.find_last_of('.') + 1);
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c){return std::tolower(c);});
        const std::string key = key_of(files_[f].folder);
        if (ext == "tex"){
            const std::string stem = EffectSafeName(EffectStem(name));
            const std::string path = data_dir_ + "battle/images/battle_fx/" + key + "_" + stem + ".png";
            if (boost::filesystem::exists(path)) continue;
            try{
                files_[f].file.WriteFile(dir + key + "_" + stem + ".tex");
                TexFile tex(dir + key + "_" + stem + ".tex");
                tex.SavePng(path);
            }
            catch (const std::exception& ex){
                // Many of the original textures are dummies.
            }
        }
        else if (ext == "s"){
            // Only the files that are sprite lists, with the layout known.
            std::vector<SpriteFile::Frame> frames;
            try{
                frames = SpriteFile(EffectBytes(files_[f].file)).GetFrames();
            }
            catch (const std::runtime_error&){
                continue;
            }
            const std::string sprite_name = key + "_" + EffectSafeName(EffectStem(name));
            // All the quads one after the other, for the effects that pick them by number.
            file << "Game.EffectSprites[\"" << sprite_name << "\"] = {\n";
            for (const SpriteFile::Frame& quads : frames){
                for (const SpriteFile::Quad& quad : quads){
                    file << "    {u = " << quad.u << ", v = " << quad.v << ", w = " << quad.w << ", h = " << quad.h
                         << ", ox = " << quad.x << ", oy = " << quad.y << "},\n";
                }
            }
            file << "}\n";
            // The frames, with their quads.
            animations << "Game.EffectAnimations[\"" << sprite_name << "\"] = {\n";
            for (const SpriteFile::Frame& quads : frames){
                animations << "    {";
                for (size_t q = 0; q < quads.size(); ++ q){
                    animations << (q > 0 ? ", " : "") << "{" << quads[q].x << ", " << quads[q].y << ", " << quads[q].u << ", "
                               << quads[q].v << ", " << quads[q].w << ", " << quads[q].h << "}";
                }
                animations << "},\n";
            }
            animations << "}\n";
        }
    }
}
