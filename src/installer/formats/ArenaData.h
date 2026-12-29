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

#include <cstdint>
#include <string>
#include <vector>
#include "installer/effects/ExeImage.h"

/**
 * What the arena of the battle square needs from ff7.exe and from CO.BIN.
 *
 * Between the battles of the arena the player stops reels. Each reel shows three symbols, each one with a
 * handicap (or a bonus) for the next battle and a number of Battle Points that it is worth. The symbols, in the
 * order of the handicaps, are: the materia of each of the five kinds and all of it broken, the accessory broken,
 * the Item command sealed, the armor and the weapon broken, half speed, half accuracy, Mini, Poison, Toad, time x30
 * damage, 5 and 10 levels less, half HP, half MP, half HP and MP, no MP, no handicap, and a bonus that restores
 * half the HP. CO.BIN has the picture of the symbols (a TIM) and the table of the reels: 128 sets that are chosen
 * at random, each with three rows of seven reels (one for each pair of battles).
 */
namespace ArenaData{

    /** Symbols that exist, sets of reels, rows of a reel, reels of a set and the side of a picture of a symbol. */
    const size_t SYMBOLS = 24;
    const size_t SETS = 128;
    const size_t ROWS = 3;
    const size_t REELS = 7;
    const size_t SYMBOL_SIZE = 32;

    /** A cell of a reel: its symbol and the Battle Points it is worth. */
    struct Cell{
        uint8_t symbol = 0;
        uint32_t points = 0;
    };

    struct Data{
        /** What each symbol does, as shown to the player, in the order of the symbols. */
        std::vector<std::string> handicaps;
        /** Said when the reels start, and the title of the points that a reel gave. */
        std::string go_for_it;
        std::string earned_points;
        /** The palette of the picture that each symbol uses. */
        std::vector<uint8_t> palettes;
        /** The cells, with the index (set * ROWS + row) * REELS + reel. Empty if CO.BIN wasn't read. */
        std::vector<Cell> reels;
        /** The pictures of the symbols, SYMBOL_SIZE by SYMBOL_SIZE pixels of 4 bytes (RGBA). */
        std::vector<std::vector<uint8_t>> pictures;
    };

    /**
     * Reads the texts and the palettes from ff7.exe.
     *
     * @param[in] exe The executable.
     * @return The data, with no reels nor pictures.
     * @throws std::runtime_error if the executable doesn't have the tables.
     */
    Data ReadExe(const ExeImage& exe);

    /**
     * Reads the reels and the pictures from CO.BIN.
     *
     * @param[in] path Path to data/battle/co.bin of the disc.
     * @param[in,out] data The data to complete.
     * @throws std::runtime_error if it isn't what is expected.
     */
    void ReadCoBin(const std::string& path, Data& data);

    /**
     * Writes the data as a Lua file.
     *
     * @param[in] data The data.
     * @return The contents of the file.
     */
    std::string ToLua(const Data& data);
}
