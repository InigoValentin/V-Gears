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

#include <regex>
#include <set>
#include <sstream>
#include <tinyxml.h>
#include "WorldScriptComments.h"
#include "decompiler/world/WorldModelNames.h"

namespace{

    /** The longest text that is written in a comment. */
    constexpr size_t TEXT_LENGTH = 100;

    /** The types of entity go up to this number: a call to a bigger one is a function of the system. */
    constexpr int MAX_MODEL_TYPE = 63;

    /** Default names of the characters, by their number in the texts. */
    const char* const CHARACTERS[] = {
        "Cloud", "Barret", "Tifa", "Aerith", "Red XIII", "Yuffie", "Cait Sith", "Vincent", "Cid"
    };

    /** The calls with numbers that have a meaning, with up to two numbers. */
    const std::regex CALL(
      "\\b(SetWindowMessage|SetWindowPrompt|EnterFieldScene|CallFunction|SetActiveEntity|FaceEntity|"
      "MoveToEntity|DistanceToEntity)\\((\\d+)(?:, (\\d+))?"
    );

    const std::regex CALL_FUNCTION("\\bCallFunction\\((\\d+), (\\d+)\\)");

    /** Adds the text of an element of a dialog, replacing its tags. */
    void AddText(const TiXmlElement& element, std::string& text){
        for (const TiXmlNode* node = element.FirstChild(); node != nullptr; node = node->NextSibling()){
            if (node->ToText() != nullptr){
                text += node->Value();
                continue;
            }
            const TiXmlElement* child = node->ToElement();
            if (child == nullptr) continue;
            const std::string tag = child->Value();
            int number = -1;
            if (tag == "character" && child->QueryIntAttribute("id", &number) == TIXML_SUCCESS
              && number >= 0 && number < 9) text += std::string("{") + CHARACTERS[number] + "}";
            else if (tag == "party" && child->QueryIntAttribute("pos", &number) == TIXML_SUCCESS)
                text += "{party member " + std::to_string(number + 1) + "}";
            else if (tag == "image") text += "[button]";
            else if (tag == "next_page") text += " / ";
            else AddText(*child, text);
        }
    }

    /** Puts a text in one line, and cuts it between words if it is too long. */
    std::string OneLine(const std::string& text){
        std::istringstream words(text);
        std::string result, word;
        while (words >> word){
            if (!result.empty() && result.size() + word.size() + 1 > TEXT_LENGTH) return result + "...";
            result += (result.empty() ? "" : " ") + word;
        }
        return result;
    }

    std::string TypeName(const int type){
        const char* name = WorldModelName(type);
        return name != nullptr ? name : "type " + std::to_string(type);
    }

    std::string FunctionName(const size_t index){return "world_function_" + std::to_string(index);}
}

WorldScriptComments::WorldScriptComments(Messages messages, Places places):
  messages_(std::move(messages)), places_(std::move(places))
{}

WorldScriptComments::Messages WorldScriptComments::ReadMessages(const std::string& path){
    Messages messages;
    TiXmlDocument document(path);
    if (!document.LoadFile()) return messages;
    const TiXmlElement* root = document.RootElement();
    if (root == nullptr) return messages;
    for (
      const TiXmlElement* dialog = root->FirstChildElement("dialog"); dialog != nullptr;
      dialog = dialog->NextSiblingElement("dialog")
    ){
        // The names are world_<number>.
        const char* name = dialog->Attribute("name");
        if (name == nullptr) continue;
        const std::string full = name;
        const size_t underscore = full.rfind('_');
        if (underscore == std::string::npos || underscore + 1 >= full.size()
          || full.find_first_not_of("0123456789", underscore + 1) != std::string::npos) continue;
        std::string text;
        AddText(*dialog, text);
        messages[std::stoi(full.substr(underscore + 1))] = OneLine(text);
    }
    return messages;
}

WorldScriptComments::Places WorldScriptComments::ReadPlaces(
  const std::vector<u8>& field_table, const std::vector<std::string>& field_names
){
    // Records of 2 destinations of 12 bytes, with the field at the byte 6. The scripts count them from 1.
    Places places;
    for (size_t offset = 0; offset + 12 <= field_table.size(); offset += 12){
        const size_t field = field_table[offset + 6] | (field_table[offset + 7] << 8);
        if (field == 0 || field >= field_names.size() || field_names[field].empty()) continue;
        places[{static_cast<int>(offset / 24) + 1, static_cast<int>((offset / 12) % 2)}] = field_names[field];
    }
    return places;
}

std::string WorldScriptComments::Header(const unsigned int type, const std::string& map_name){
    const unsigned int kind = type >> 14;
    if (kind == 0){
        // Who runs them has been found in ff7.exe only for some.
        std::string when;
        if (type == 0) when = "when the map is loaded";
        else if (map_name == "wm0"){
            if (type == 6) when = "when the menu button is pressed in the Highwind";
            else if (type == 7) when = "when the Midgar Zolom catches the player";
            else if (type == 8) when = "counts down while the Midgar Zolom stays away";
            else if (type == 9) when = "when the Highwind lands on the northern cave";
        }
        return "System function " + std::to_string(type) + (when.empty() ? "" : ": " + when) + ".";
    }
    if (kind == 1){
        const int entity = (type >> 8) & 0x3F;
        const int event = type & 0xFF;
        const char* const WHEN[] = {
            "when it is created", nullptr, "all the time", "when another one touches it",
            "when the player presses the button next to it", "after the player gets off"
        };
        std::string header = TypeName(entity) + " (type " + std::to_string(entity) + "), function "
          + std::to_string(event);
        if (event < 6 && WHEN[event] != nullptr) header += std::string(": ") + WHEN[event];
        return header + ".";
    }
    if (kind == 2){
        const unsigned int mesh = (type >> 4) & 0x03FF;
        const std::string trigger = "trigger " + std::to_string(type & 0x0F);
        // Only the size of the overworld is known: 36 meshes in each row.
        const std::string where = map_name == "wm0"
          ? "mesh at column " + std::to_string(mesh % 36) + ", row " + std::to_string(mesh / 36)
          : "mesh " + std::to_string(mesh);
        return "When the player walks on the " + trigger + " of the " + where + ".";
    }
    return "";
}

std::string WorldScriptComments::AnnotateLine(const std::string& line, const Tables& tables) const{
    // The ones that have a comment already are left as they are.
    if (line.find("--") != std::string::npos) return line;
    std::string notes;
    const auto add = [&notes](const std::string& note){notes += (notes.empty() ? "" : "; ") + note;};
    for (std::sregex_iterator match(line.begin(), line.end(), CALL), end; match != end; ++ match){
        const std::string call = (*match)[1];
        const int first = std::stoi((*match)[2]);
        const int second = (*match)[3].matched ? std::stoi((*match)[3]) : -1;
        if (call == "SetWindowMessage" || call == "SetWindowPrompt"){
            const auto message = messages_.find(first);
            if (message != messages_.end() && !message->second.empty()) add(message->second);
        }
        else if (call == "EnterFieldScene"){
            const auto place = places_.find({first, second});
            if (place != places_.end()) add("field " + place->second);
        }
        else if (call == "CallFunction"){
            if (first > MAX_MODEL_TYPE){
                const auto target = tables.system.find(second);
                if (target != tables.system.end())
                    add("system function " + std::to_string(second) + ", " + FunctionName(target->second));
            }
            else{
                const auto target = tables.entity.find({first, second});
                add(TypeName(first)
                  + (target != tables.entity.end() ? ", " + FunctionName(target->second) : std::string()));
            }
        }
        else if (WorldModelName(first) != nullptr) add(TypeName(first));
    }
    return notes.empty() ? line : line + " -- " + notes;
}

void WorldScriptComments::Annotate(
  const std::vector<u8>& event_data, std::vector<std::string>& functions, const std::string& map_name
) const{
    // The type of each function is in the first 2 bytes of its entry of 4.
    const auto type_of = [&event_data](const size_t index){
        return static_cast<unsigned int>(event_data[index * 4] | (event_data[index * 4 + 1] << 8));
    };
    const auto has_type = [&](const size_t index){
        return !functions[index].empty() && index * 4 + 1 < event_data.size();
    };
    Tables tables;
    for (size_t index = 0; index < functions.size(); ++ index){
        if (!has_type(index)) continue;
        const unsigned int type = type_of(index);
        if (type >> 14 == 0) tables.system[type] = index;
        else if (type >> 14 == 1) tables.entity[{(type >> 8) & 0x3F, type & 0xFF}] = index;
    }
    // Which functions call each one. The calls that choose it while they run are not known.
    std::map<size_t, std::set<size_t>> callers;
    for (size_t index = 0; index < functions.size(); ++ index){
        const std::string& code = functions[index];
        for (std::sregex_iterator match(code.begin(), code.end(), CALL_FUNCTION), end; match != end; ++ match){
            const int model = std::stoi((*match)[1]);
            const int number = std::stoi((*match)[2]);
            if (model > MAX_MODEL_TYPE){
                const auto target = tables.system.find(number);
                if (target != tables.system.end()) callers[target->second].insert(index);
            }
            else{
                const auto target = tables.entity.find({model, number});
                if (target != tables.entity.end()) callers[target->second].insert(index);
            }
        }
    }
    for (size_t index = 0; index < functions.size(); ++ index){
        if (functions[index].empty()) continue;
        std::string result;
        if (has_type(index)){
            const std::string header = Header(type_of(index), map_name);
            if (!header.empty()) result += "-- " + header + "\n";
        }
        if (callers.count(index) > 0){
            std::string list;
            for (const size_t caller : callers[index]) list += (list.empty() ? "" : ", ") + FunctionName(caller);
            result += "-- Called by " + list + ".\n";
        }
        std::istringstream code(functions[index]);
        for (std::string line; std::getline(code, line);) result += AnnotateLine(line, tables) + "\n";
        functions[index] = result;
    }
}
