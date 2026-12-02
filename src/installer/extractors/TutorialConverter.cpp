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

#include <sstream>
#include "installer/tables/Characters.h"
#include "TutorialConverter.h"

namespace{

    const char* const BUTTONS[] = {
      "UP", "DOWN", "LEFT", "RIGHT", "MENU", "CANCEL", "EXTRA", "CONFIRM", "R1", "R2", "L1", "L2"
    };

    std::string Escape(const std::string& text){
        std::string out;
        for (const char c : text){
            if (c == '\\' || c == '"') out += '\\';
            if (c == '\n') out += "\\n";
            else out += c;
        }
        return out;
    }

}

std::string TutorialConverter::Convert(const std::vector<uint8_t>& data){
    if (data.size() < 2) return "";
    const auto word = [&data](const size_t position){
        return static_cast<size_t>(data[position] | (data[position + 1] << 8));
    };
    const size_t count = word(0) / 2;
    if (count == 0 || count * 2 > data.size()) return "";
    std::ostringstream out;
    out << "-- Tutorials of the menus, converted from the files of the game.\nreturn {\n";
    for (size_t i = 0; i < count; ++ i){
        size_t position = word(i * 2);
        if (position >= data.size()) return "";
        out << "    {\n";
        bool ended = false;
        while (!ended && position < data.size()){
            const uint8_t command = data[position ++];
            if (command == 0x00 || command == 0x12){
                // Wait (a word), and the position of the window (two words).
                const size_t words = command == 0x12 ? 2 : 1;
                if (position + words * 2 > data.size()) return "";
                if (command == 0x00) out << "        {\"wait\", " << word(position) << "},\n";
                else out << "        {\"window\", " << word(position) << ", " << word(position + 2) << "},\n";
                position += words * 2;
            }
            else if (command >= 0x02 && command <= 0x0D){
                out << "        {\"key\", \"" << BUTTONS[command - 0x02] << "\"},\n";
            }
            else if (command == 0x10){
                std::string text;
                for (; position < data.size() && data[position] != 0xFF; ++ position){
                    const uint8_t c = data[position];
                    // 0xFA-0xFE are codes followed by a byte.
                    if (c >= 0xFA && c <= 0xFE) ++ position;
                    else if (c == 0xE7) text += '\n';
                    else if (ENGLISH_CHARS[c] != 0 || c == 0x00) text += static_cast<char>(ENGLISH_CHARS[c]);
                }
                if (position >= data.size()) return "";
                ++ position;
                out << "        {\"text\", \"" << Escape(text) << "\"},\n";
            }
            else if (command == 0x11){
                out << "        {\"end\"},\n";
                ended = true;
            }
            // 0x01, 0x0E, 0x0F and the rest do nothing.
        }
        if (!ended) out << "        {\"end\"},\n";
        out << "    },\n";
    }
    out << "}\n";
    return out.str();
}

std::string TutorialConverter::FileOfField(const std::string& field_name){
    if (field_name == "junpb_2") return "junpb";
    if (field_name == "mds7_w2") return "mds7_w";
    if (field_name == "mds7pb_1" || field_name == "mds7pb_2") return "mds7pb";
    return "";
}
