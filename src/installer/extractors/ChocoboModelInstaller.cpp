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

#include "installer/extractors/ChocoboModelInstaller.h"

void ChocoboModelInstaller::Install(WorldArchive& archive, const ChocoboExe::Tables& exe){
    exe_ = exe;
    WorldModelInstaller::Install(archive);
}

bool ChocoboModelInstaller::IsModel(const std::string& file_name) const{
    return file_name.size() > 4 && file_name.compare(file_name.size() - 4, 4, ".hrc") == 0;
}

std::string ChocoboModelInstaller::TempDir() const{return output_dir_ + "temp/chocobo_models/";}

std::string ChocoboModelInstaller::ModelsDir() const{return data_dir_ + "minigame/chocobo/";}

void ChocoboModelInstaller::AddAnimations(const std::string& model_name, Ogre::SkeletonPtr& skeleton) const{
    for (const ChocoboExe::Model& model : exe_.models){
        if (model.name != model_name) continue;
        for (const std::string& animation : model.animations) AddAnimation(model_name, animation, skeleton);
    }
}
