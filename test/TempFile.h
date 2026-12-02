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
#include <fstream>
#include <string>

/**
 * A file with some text in the temporary folder, for the tests of the code that reads files by their path. It is
 * deleted when the object goes away.
 */
class TempFile{

    public:

        explicit TempFile(const std::string& content, const std::string& extension = ".xml"):
          path_((boost::filesystem::temp_directory_path() / boost::filesystem::unique_path("vgears-%%%%%%%%")).string() + extension)
        {
            std::ofstream out(path_.c_str(), std::ios::binary);
            out << content;
        }

        ~TempFile(){boost::filesystem::remove(path_);}

        TempFile(const TempFile&) = delete;

        TempFile& operator=(const TempFile&) = delete;

        /** Path of the file. */
        const std::string& Path() const{return path_;}

    private:

        std::string path_;
};
