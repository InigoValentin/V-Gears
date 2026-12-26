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

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include "installer/effects/SubmarineHud.h"
#include "installer/effects/X86Machine.h"

namespace SubmarineHud{

    namespace{

        /** The code of 0x785650 asks 0x7992c0 to draw each picture; it has 16 arguments. */
        const uint32_t DRAW_SPRITE = 0x7992c0;
        const uint32_t DRAW_HUD = 0x785650;
        /** Fills the table of pictures with their fixed values. */
        const uint32_t FILL_TABLE = 0x789705;
        /** The mode of the screen of ff7.exe (hi-res, 640 x 480) and the numbers that it derives from it. */
        const uint32_t SCREEN_MODE = 0xe6590c;
        const uint32_t SCREEN_CENTRE_X = 0xe6591c;
        const uint32_t SCREEN_CENTRE_Y = 0xe65918;
        const uint32_t GET_MODE = 0x404d80;
        const uint32_t HI_RES = 2;
        const int WIDTH = 640;
        const int HEIGHT = 480;
        /** The screen starts this many rows down in the numbers of the code (0xe654fc in the hi-res mode). */
        const int TOP = 30;
        /** The pictures are drawn in the hi-res mode at twice the size they have in the table. */
        const int SCALE = 2;
        const int PAGE = 256;
        /** Functions that the drawing would call and that don't matter for the places and the parts. */
        const uint32_t STUBS[] = {0x66dc3bu, 0x66e115u, 0x66e0d3u, 0x66c8b0u};
        /** Where the code keeps the pointers to the groups of the textures (hud, a, b, c, d). */
        const uint32_t GROUPS[] = {0xe8aa34u, 0xe8aa3cu, 0xe8a108u, 0xe8a754u, 0xe8ab70u};

        struct Raw{
            int x, y, u, v, width, height, mode;
            std::array<uint32_t, 4> colours;
        };

        /** Splits a range of the 512 x 512 texture at the line between the pages: each part is in one page. */
        std::vector<std::pair<int, int>> Split(const int start, const int size){
            std::vector<std::pair<int, int>> parts;
            const int end = start + size;
            if (start < PAGE && end > PAGE){
                parts.emplace_back(start, PAGE - start);
                parts.emplace_back(PAGE, end - PAGE);
            }
            else parts.emplace_back(start, size);
            return parts;
        }
    }

    std::vector<Piece> Read(const ExeImage& exe){
        X86Machine machine(exe);
        machine.WriteDword(SCREEN_MODE, HI_RES);
        machine.WriteDword(SCREEN_CENTRE_X, WIDTH / 2);
        machine.WriteDword(SCREEN_CENTRE_Y, HEIGHT / 2 + TOP);
        machine.Replace(GET_MODE, [](){return HI_RES;}, 0);
        for (const uint32_t stub : STUBS) machine.Replace(stub, [](){return 0u;}, 0);
        uint32_t next = X86Machine::SCRATCH;
        for (const uint32_t group : GROUPS){
            machine.WriteDword(group, next);
            next += 0x200;
        }
        std::vector<Raw> raws;
        machine.Replace(DRAW_SPRITE, [&](){
            // x, y, u, v, width, height, mode, five numbers of the groups, and the colours of the corners.
            Raw raw{};
            raw.x = static_cast<int>(machine.GetArgument(0));
            raw.y = static_cast<int>(machine.GetArgument(1));
            raw.u = static_cast<int16_t>(machine.GetArgument(2));
            raw.v = static_cast<int16_t>(machine.GetArgument(3));
            raw.width = static_cast<int16_t>(machine.GetArgument(4));
            raw.height = static_cast<int16_t>(machine.GetArgument(5));
            raw.mode = static_cast<int16_t>(machine.GetArgument(6));
            for (unsigned int i = 0; i < 4; ++ i) raw.colours[i] = machine.GetArgument(12 + i);
            raws.push_back(raw);
            return 0u;
        }, 0);
        machine.Call(FILL_TABLE);
        machine.Call(DRAW_HUD);
        if (raws.empty()) throw std::runtime_error("ff7.exe doesn't draw the panels of the submarine minigame as expected");
        std::vector<Piece> pieces;
        for (size_t number = 0; number < raws.size(); ++ number){
            const Raw& raw = raws[number];
            const int u = raw.u * SCALE;
            const int v = raw.v * SCALE;
            const int width = raw.width * SCALE;
            const int height = raw.height * SCALE;
            if (width <= 0 || height <= 0 || u < 0 || v < 0 || u + width > 2 * PAGE || v + height > 2 * PAGE) continue;
            for (const auto& across : Split(u, width)){
                for (const auto& down : Split(v, height)){
                    Piece piece;
                    piece.index = static_cast<int>(number);
                    piece.page = (across.first >= PAGE ? 1 : 0) + (down.first >= PAGE ? 2 : 0);
                    piece.x = raw.x + (across.first - u);
                    piece.y = raw.y - TOP + (down.first - v);
                    piece.width = across.second;
                    piece.height = down.second;
                    piece.u = across.first % PAGE;
                    piece.v = down.first % PAGE;
                    piece.mode = raw.mode;
                    piece.colours = raw.colours;
                    pieces.push_back(piece);
                }
            }
        }
        return pieces;
    }

    std::string ToLua(const std::vector<Piece>& pieces){
        std::ostringstream out;
        out << "    hud = {\n";
        for (const Piece& piece : pieces){
            out << "        {index = " << piece.index << ", page = " << piece.page + 1 << ", x = " << piece.x << ", y = " << piece.y << ", width = "
              << piece.width << ", height = " << piece.height << ", u = " << piece.u << ", v = " << piece.v
              << ", mode = " << piece.mode << ", colour = {";
            for (size_t i = 0; i < piece.colours.size(); ++ i) out << (i > 0 ? ", " : "") << piece.colours[i];
            out << "}},\n";
        }
        out << "    },\n";
        return out.str();
    }
}
