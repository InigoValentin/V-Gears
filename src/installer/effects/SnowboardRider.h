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

#pragma once

#include <array>
#include <string>
#include <vector>
#include "installer/effects/ExeImage.h"

/**
 * The riders of the snowboard minigame, posed by ff7.exe.
 *
 * A rider is made of parts, models of the TMD file of the minigame, moved by a skeleton whose joints ff7.exe turns
 * from pose to pose. The poses are read by running the code of ff7.exe that places the parts, so the engine only
 * has to place each part where it is in a pose, and go from one pose to the next.
 */
namespace SnowboardRider{

    /**
     * Where a part is in a pose, in the units of the PlayStation with y down: a point p of the model of the part is
     * at p * rotation + position, with p as a row.
     */
    struct Placement{

        /** The rotation, by rows. */
        std::array<float, 9> rotation{};

        std::array<float, 3> position{};
    };

    /**
     * A part of a rider.
     */
    struct Part{

        /** The model of the TMD file. */
        int object = 0;

        /** Flags the part is drawn with. */
        int flags = 0;
    };

    /**
     * A rider: Cloud, and the two characters that ride in the Gold Saucer when they lead the party.
     */
    struct Rider{

        std::vector<Part> parts;

        /** Where each part is in each pose, by pose and then by part. */
        std::vector<std::vector<Placement>> poses;
    };

    /**
     * Reads the riders.
     *
     * @param[in] exe ff7.exe, of the version that SnowboardExe knows.
     * @return The riders, in the order that ff7.exe numbers them.
     * @throw std::runtime_error If the code doesn't run as expected.
     */
    std::vector<Rider> Read(const ExeImage& exe);

    /**
     * Writes the riders as a Lua script that defines SnowboardRiders.
     *
     * @param[in] riders The riders.
     * @return The script.
     */
    std::string ToLua(const std::vector<Rider>& riders);
}
