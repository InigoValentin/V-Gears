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

#pragma once

#include <boost/filesystem.hpp>
#include "formats/FF7NameLookup.h"

/**
 * Makes the data folder of the repository (data/, with the files of the engine such as the metadata of the models) the
 * current folder while it lives, for the code that reads those files by a relative path.
 */
class InDataFolder{

    public:

        InDataFolder(): previous_(boost::filesystem::current_path()){
            boost::filesystem::current_path(boost::filesystem::path(VGEARS_SOURCE_DIR) / "data");
            // The metadata of the models is read once, from the folder where the program is the first time: the ones that an
            // earlier test read from another folder are not the ones of this.
            VGears::NameLookup::Forget();
        }

        ~InDataFolder(){
            boost::filesystem::current_path(previous_);
            VGears::NameLookup::Forget();
        }

        InDataFolder(const InDataFolder&) = delete;

        InDataFolder& operator=(const InDataFolder&) = delete;

    private:

        boost::filesystem::path previous_;
};
