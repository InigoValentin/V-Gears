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

/** What an effect of the game is of. */
enum class EffectKind{MAGIC, ENEMY_SKILL, SUMMON, IMPACT, ENEMY_ATTACK, LIMIT, LIMIT_HIT};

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
         * @return The enemy skills that can be recorded.
         */
        static const std::vector<unsigned int>& GetSupportedEnemySkills();

        /**
         * Records an enemy skill on one target. If it goes from the caster to the target, its places are in the
         * scene, and the recording says how far from it the caster is.
         *
         * @param[in] effect Number of the skill.
         * @return The recording.
         * @throws std::runtime_error if it isn't supported or fails.
         */
        Recording RecordEnemySkill(unsigned int effect) const;

        /**
         * @return The effects of the enemy attacks that can be recorded.
         */
        static const std::vector<unsigned int>& GetSupportedEnemyAttacks();

        /**
         * Records the effect of an enemy attack on one target, as {@see RecordEnemySkill} does.
         *
         * @param[in] effect Number of the effect, as the attacks of the battle scenes have it.
         * @return The recording.
         * @throws std::runtime_error if it isn't supported or fails.
         */
        Recording RecordEnemyAttack(unsigned int effect) const;

        /**
         * @return The effects of the limit breaks that can be recorded.
         */
        static const std::vector<unsigned int>& GetSupportedLimits();

        /**
         * Records the effect of a limit break on one target, as {@see RecordEnemySkill} does.
         *
         * @param[in] effect Number of the effect, as the attacks of the kernel have it.
         * @return The recording.
         * @throws std::runtime_error if it isn't supported or fails.
         */
        Recording RecordLimit(unsigned int effect) const;

        /**
         * @return The hits of Tifa's limits that can be recorded, one for each of her techniques and in their
         * order.
         */
        static const std::vector<unsigned int>& GetSupportedLimitHits();

        /**
         * Records the effect of a hit of one of Tifa's limits on one target, as {@see RecordLimit} does.
         *
         * @param[in] hit Number of the technique, from 0.
         * @return The recording.
         * @throws std::runtime_error if there is none or it fails.
         */
        Recording RecordLimitHit(unsigned int hit) const;

        /**
         * @return The impacts that can be recorded.
         */
        static const std::vector<unsigned int>& GetSupportedImpacts();

        /**
         * Records an impact: what is shown on a target when a physical attack hits it.
         *
         * @param[in] impact Number of the impact, as the weapons and the attacks have it.
         * @return The recording.
         * @throws std::runtime_error if there is none or it fails.
         */
        Recording RecordImpact(unsigned int impact) const;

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

        /**
         * Identifies what an effect runs, to record only once the ones that are the same: two effects with the same
         * text have the same recording, if the recording of one of them says it didn't read its number.
         *
         * @param[in] effect Number of the effect.
         * @param[in] kind What the effect is of.
         * @return The identifier, empty if the effect is never the same as another.
         */
        std::string GetRoutine(unsigned int effect, EffectKind kind) const;

    private:

        Recording Record(unsigned int effect, EffectKind kind) const;

        /**
         * Records an effect, telling it that the models have a number of points. The last argument is set if it
         * fails because it asks for too many different points.
         */
        Recording Record(unsigned int effect, EffectKind kind, uint16_t point_count, bool& too_many_points) const;

        const ExeImage& exe_;

        FileReader files_;
};
