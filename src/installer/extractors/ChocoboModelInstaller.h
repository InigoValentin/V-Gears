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

#pragma once

#include <string>
#include "WorldModelInstaller.h"
#include "installer/formats/ChocoboExe.h"

/**
 * Converts the models of the chocobo race (the chocobos and their riders, in data/minigame/chocobo.lgp) to
 * game/minigame/chocobo, as chocobo_NAME.mesh with their skeletons and animations (the ones that the table of the
 * code of ff7.exe gives to each) and textures.
 */
class ChocoboModelInstaller: public WorldModelInstaller{

    public:

        using WorldModelInstaller::WorldModelInstaller;

        /**
         * Converts the models. Errors are written to the log.
         *
         * @param[in] archive The archive of the minigame.
         * @param[in] exe The table of the models.
         */
        void Install(WorldArchive& archive, const ChocoboExe::Tables& exe);

    protected:

        bool IsModel(const std::string& file_name) const override;
        std::string OutputPrefix() const override{return "chocobo_";}
        std::string TempDir() const override;
        std::string ModelsDir() const override;
        void AddAnimations(const std::string& model_name, Ogre::SkeletonPtr& skeleton) const override;

    private:

        ChocoboExe::Tables exe_;
};
