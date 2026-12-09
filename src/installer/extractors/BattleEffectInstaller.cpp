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

#include <cstdlib>
#include <Ogre.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <list>
#include <map>
#include <mutex>
#include <set>
#include <cctype>
#include <algorithm>
#include <boost/filesystem.hpp>
#include <OgreMesh.h>
#include "installer/effects/EffectRecorder.h"
#include "installer/effects/RecordedEffects.h"
#include "installer/effects/SpriteFile.h"
#include "installer/tables/BattleCameraScripts.h"
#include "installer/steps/TaskPool.h"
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
std::vector<uint8_t> EffectBytes(const File& file){
    std::vector<uint8_t> bytes(file.GetFileSize());
    if (!bytes.empty()) file.GetFileBuffer(bytes.data(), 0, file.GetFileSize());
    return bytes;
}

/**
 * Gets a text in lower case.
 */
std::string EffectLower(std::string text){
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c){return std::tolower(c);});
    return text;
}

/**
 * The files of the recorded effects, from magic.lgp.
 *
 * Effects are recorded in several threads, which share it.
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
        {
            for (LgpEntry& entry : files_) index_[EffectLower(entry.name)].push_back(&entry);
        }

        std::vector<uint8_t> ReadFile(const std::string& folder, const std::string& name) override{
            std::lock_guard<std::mutex> lock(mutex_);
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
            // The effects use the same textures: each is read once.
            std::lock_guard<std::mutex> lock(mutex_);
            LgpEntry& entry = Find(folder, EffectStem(name) + ".tex");
            auto known = textures_.find(&entry);
            if (known == textures_.end()){
                const TexFile tex = Open(entry);
                const Texture data{tex.GetWidth(), tex.GetHeight(), tex.GetPaletteCount(), tex.GetPaletteRow()};
                known = textures_.emplace(&entry, data).first;
            }
            return known->second;
        }

        std::string SaveImage(const std::string& folder, const std::string& name, unsigned int palette) override{
            std::lock_guard<std::mutex> lock(mutex_);
            LgpEntry& entry = Find(folder, EffectStem(name) + ".tex");
            // Many effects use the same images.
            const auto saved = images_.find({&entry, palette});
            if (saved != images_.end()) return saved->second;
            // The name has the folder of the file, as different folders have files with the same name.
            std::string key = entry.folder.empty() ? "common" : entry.folder;
            if (key.compare(0, PREFIX.size(), PREFIX) == 0) key = key.substr(PREFIX.size());
            const std::string image = "battle_fx/" + EffectSafeName(key) + "_" + EffectSafeName(EffectStem(name))
              + "_p" + std::to_string(palette) + ".png";
            Open(entry).SavePng(image_dir_ + image, palette);
            if (!boost::filesystem::exists(image_dir_ + image))
                throw std::runtime_error("Can't save the image " + image + ".");
            images_.emplace(std::make_pair(&entry, palette), image);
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
            const std::string wanted = PREFIX + EffectLower(folder);
            LgpEntry* root = nullptr;
            const auto found = index_.find(name);
            if (found != index_.end()){
                for (LgpEntry* entry : found->second){
                    if (entry->folder == wanted) return *entry;
                    if (entry->folder.empty()) root = entry;
                }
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

        /** Held by the public functions: the disk, the files read from it and the lists of what is known. */
        std::mutex mutex_;

        std::vector<LgpEntry>& files_;

        DiskImage& disk_image_;

        /** The files read from the disk. A list, so they stay where they are. */
        std::list<LgpEntry> disk_files_;

        std::string image_dir_;

        /** The files of the archive, by their name in lower case. */
        std::map<std::string, std::vector<LgpEntry*>> index_;

        /** The data of the textures already read. */
        std::map<const LgpEntry*, Texture> textures_;

        /** The names of the images already saved, by texture and palette. */
        std::map<std::pair<const LgpEntry*, unsigned int>, std::string> images_;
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
    WriteBattleCameras();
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
    const std::string skill_dir = data_dir_ + "battle/effects/enemy_skill/";
    boost::filesystem::remove_all(skill_dir);
    boost::filesystem::create_directories(skill_dir);
    const std::string attack_dir = data_dir_ + "battle/effects/enemy_attack/";
    boost::filesystem::remove_all(attack_dir);
    boost::filesystem::create_directories(attack_dir);
    const std::string limit_dir = data_dir_ + "battle/effects/limit/";
    boost::filesystem::remove_all(limit_dir);
    boost::filesystem::create_directories(limit_dir);
    const std::string limit_hit_dir = data_dir_ + "battle/effects/limit_hit/";
    boost::filesystem::remove_all(limit_hit_dir);
    boost::filesystem::create_directories(limit_hit_dir);
    const std::string impact_dir = data_dir_ + "battle/effects/impact/";
    boost::filesystem::remove_all(impact_dir);
    boost::filesystem::create_directories(impact_dir);
    try{
        const ExeImage exe(*exe_path);
        const EffectRecorder recorder(exe, [&](const std::string& folder, const std::string& name){
            return assets.ReadFile(folder, name);
        });
        // An effect to record, and the messages about it. They are written at the end, in the order of the list, as
        // threads writing at once would mix them.
        struct Job{
            std::string dir;
            std::string kind;
            unsigned int effect;
            EffectKind effect_kind;
            std::function<Recording()> record;
            std::string routine;
            std::ostringstream notes;
            std::ostringstream warnings;
        };
        std::list<Job> jobs;
        const char* only_effects = std::getenv("VG_ONLY_EFFECTS");
        // The effects of a task are recorded one after the other. The ones that can be the same are in one.
        std::vector<std::vector<Job*>> tasks;
        std::map<std::string, size_t> routine_tasks;
        const auto add = [&](
          const std::string& job_dir, const char* kind, EffectKind effect_kind,
          const std::vector<unsigned int>& effects, Recording (EffectRecorder::*record)(unsigned int) const
        ){
            for (unsigned int effect : effects){
                // For development: VG_ONLY_EFFECTS="enemy attack effect:119,magic effect:25" records only those.
                if (only_effects != nullptr
                  && (std::string(",") + only_effects + ",").find(
                    std::string(",") + kind + ":" + std::to_string(effect) + ","
                  ) == std::string::npos)
                    continue;
                jobs.emplace_back();
                Job& job = jobs.back();
                job.dir = job_dir;
                job.kind = kind;
                job.effect = effect;
                job.effect_kind = effect_kind;
                job.record = [&recorder, record, effect](){return (recorder.*record)(effect);};
                job.routine = recorder.GetRoutine(effect, effect_kind);
                if (!job.routine.empty()){
                    const auto known = routine_tasks.emplace(job.routine, tasks.size());
                    if (!known.second){
                        tasks[known.first->second].push_back(&job);
                        continue;
                    }
                }
                tasks.push_back({&job});
            }
        };
        add(dir, "magic effect", EffectKind::MAGIC, EffectRecorder::GetSupportedEffects(), &EffectRecorder::RecordMagic);
        add(
          skill_dir, "enemy skill", EffectKind::ENEMY_SKILL, EffectRecorder::GetSupportedEnemySkills(),
          &EffectRecorder::RecordEnemySkill
        );
        add(
          attack_dir, "enemy attack effect", EffectKind::ENEMY_ATTACK, EffectRecorder::GetSupportedEnemyAttacks(),
          &EffectRecorder::RecordEnemyAttack
        );
        add(
          limit_dir, "limit effect", EffectKind::LIMIT, EffectRecorder::GetSupportedLimits(),
          &EffectRecorder::RecordLimit
        );
        add(
          limit_hit_dir, "limit hit", EffectKind::LIMIT_HIT, EffectRecorder::GetSupportedLimitHits(),
          &EffectRecorder::RecordLimitHit
        );
        add(
          impact_dir, "impact", EffectKind::IMPACT, EffectRecorder::GetSupportedImpacts(),
          &EffectRecorder::RecordImpact
        );
        add(
          summon_dir, "summon effect", EffectKind::SUMMON, EffectRecorder::GetSupportedSummons(),
          &EffectRecorder::RecordSummon
        );
        // The summons take the longest, so they start first.
        std::stable_partition(tasks.begin(), tasks.end(), [](const std::vector<Job*>& task){
            return task.front()->effect_kind == EffectKind::SUMMON;
        });
        {
            TaskPool pool;
            for (const std::vector<Job*>& task : tasks){
                pool.Run([&task, &assets](){
                    std::map<std::string, RecordedFile> recorded;
                    for (Job* job : task){
                        WriteRecordedEffect(
                          job->dir, job->kind, job->effect, assets, job->record, job->routine, recorded,
                          job->notes, job->warnings
                        );
                    }
                });
            }
            pool.Wait();
        }
        for (const Job& job : jobs){
            std::cout << job.notes.str() << std::flush;
            std::cerr << job.warnings.str() << std::flush;
        }
    }
    catch (const std::exception& ex){
        std::cerr << "[WARNING] Can't record the battle effects: " << ex.what() << std::endl;
    }
}

void BattleEffectInstaller::WriteRecordedEffect(
  const std::string& dir, const std::string& kind, unsigned int effect, EffectAssets& assets,
  const std::function<Recording()>& record, const std::string& routine, std::map<std::string, RecordedFile>& files,
  std::ostream& notes, std::ostream& warnings
){
    // An effect that fails doesn't stop the others.
    try{
        // Says if what was recorded isn't all as in the game.
        const auto report = [&](unsigned int approximate, unsigned int left_out){
            if (approximate == 0 && left_out == 0) return;
            notes << "The " << kind << " " << effect << " isn't exact: " << approximate
              << " places are approximate and " << left_out << " shapes are left out." << std::endl;
        };
        RecordedFile recorded;
        const auto same = routine.empty() ? files.end() : files.find(routine);
        if (same != files.end()){
            recorded = same->second;
            report(recorded.approximate, recorded.left_out);
        }
        else{
            std::ostringstream text;
            RecordedEffects::WriteHeader(text);
            const Recording recording = record();
            report(recording.approximate, recording.left_out);
            RecordedEffects::WriteEffect(text, recording, assets);
            recorded = {text.str(), recording.approximate, recording.left_out};
            // One that reads its number could do something else with another.
            if (!routine.empty() && !recording.reads_number) files.emplace(routine, recorded);
        }
        // It's written once it's complete, so a failure doesn't leave half a file.
        std::ofstream file(dir + std::to_string(effect) + ".lua");
        file << recorded.text;
        file.close();
        if (!file) throw std::runtime_error("Can't write its file.");
    }
    catch (const std::exception& ex){
        warnings << "[WARNING] Can't record the " << kind << " " << effect << ": " << ex.what() << std::endl;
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

void BattleEffectInstaller::WriteEffectSprites(){
    // The sprite files (.s) are lists of frames, and every frame a list of quads of a sprite sheet: all the quads
    // are written one after the other, for the effects that pick them by number.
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
            file << "Game.EffectSprites[\"" << sprite_name << "\"] = {\n";
            for (const SpriteFile::Frame& quads : frames){
                for (const SpriteFile::Quad& quad : quads){
                    file << "    {u = " << quad.u << ", v = " << quad.v << ", w = " << quad.w << ", h = " << quad.h
                         << ", ox = " << quad.x << ", oy = " << quad.y << "},\n";
                }
            }
            file << "}\n";
        }
    }
}
