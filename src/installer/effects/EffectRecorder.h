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

#include <functional>
#include <string>
#include <vector>
#include "installer/effects/ExeImage.h"
#include "installer/effects/Recording.h"

/**
 * Records effects of ff7.exe.
 */
class EffectRecorder{

    public:

        /**
         * Reads a file the effects load, given its folder and name, like "MAGIC/FIRE" and "FI_A01.SPT". Throws
         * std::runtime_error if it can't.
         */
        using FileReader = std::function<std::vector<uint8_t>(const std::string&, const std::string&)>;

        /**
         * Constructor.
         *
         * @param[in] exe The executable of the game.
         * @param[in] files Reads the files of the effects.
         * @throws std::runtime_error if it isn't the supported version.
         */
        EffectRecorder(const ExeImage& exe, FileReader files);

        /**
         * @return The magic effects that can be recorded. The others draw with functions that aren't replaced yet.
         */
        static const std::vector<unsigned int>& GetSupportedEffects();

        /**
         * Records a magic effect on one target.
         *
         * @param[in] effect Number of the effect.
         * @return The recording.
         * @throws std::runtime_error if the effect isn't supported or fails.
         */
        Recording RecordMagic(unsigned int effect) const;

        /**
         * @return The summon effects that can be recorded.
         */
        static const std::vector<unsigned int>& GetSupportedSummons();

        /**
         * Records the effect of a summon. Its places are in the battle scene or from its creature, which isn't
         * part of the recording, as neither is its camera.
         *
         * @param[in] effect Number of the effect.
         * @return The recording.
         * @throws std::runtime_error if the effect isn't supported or fails.
         */
        Recording RecordSummon(unsigned int effect) const;

    private:

        Recording Record(unsigned int effect, bool summon) const;

        const ExeImage& exe_;

        FileReader files_;
};
