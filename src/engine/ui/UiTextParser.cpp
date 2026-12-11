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

#include <cstdlib>
#include <sstream>
#include <OgreStringConverter.h>
#include "UiTextParser.h"

const char* const UiTextParser::TIMER_VARIABLE = "UITextAreaTimer";

UiTextParser::UiTextParser(const Sources& sources, std::vector<TextChar>& text):
  sources_(sources), text_(text), uses_timer_(false), fixed_width_(false), flash_(false),
  rainbow_(false)
{}

void UiTextParser::Parse(TiXmlNode* node, const Ogre::ColourValue& colour){
    for (; node != nullptr; node = node->NextSibling()){
        if (node->ToText() != nullptr) AddString(node->ToText()->Value(), colour);
        else if (node->ToElement() != nullptr){
            const Ogre::ColourValue content_colour = ParseElement(*node->ToElement(), colour);
            Parse(node->FirstChild(), content_colour);
        }
    }
}

Ogre::ColourValue UiTextParser::ParseElement(
  const TiXmlElement& element, const Ogre::ColourValue& colour
){
    const std::string& name = element.ValueStr();
    if (name == "colour"){
        const char* value = element.Attribute("value");
        if (value != nullptr) return Ogre::StringConverter::parseColourValue(value);
    }
    else if (name == "pause_ok"){
        TextChar character;
        character.pause_ok = true;
        text_.push_back(character);
    }
    else if (name == "pause"){
        const char* time = element.Attribute("time");
        if (time != nullptr){
            TextChar character;
            // The time of the pause is in frames of the game (30 per second), as in the original
            // game.
            character.pause_time = Ogre::StringConverter::parseReal(time) / 30.0f;
            text_.push_back(character);
        }
    }
    else if (name == "next_page"){
        TextChar character;
        character.next_page = true;
        text_.push_back(character);
    }
    else if (name == "timer"){
        uses_timer_ = true;
        AddVariable(TIMER_VARIABLE, colour);
    }
    else if (name == "variable"){
        const char* variable = element.Attribute("name");
        const char* format = element.Attribute("format");
        int width = 0;
        element.QueryIntAttribute("width", &width);
        if (variable != nullptr){
            AddVariable(
              variable, colour, width > 0 ? width : 0, format != nullptr && std::string(format) == "hex"
            );
        }
    }
    else if (name == "stored_text"){
        int offset = 0;
        int length = 0;
        if (
          element.QueryIntAttribute("offset", &offset) == TIXML_SUCCESS
          && element.QueryIntAttribute("length", &length) == TIXML_SUCCESS
        ) AddName(sources_.stored_text(offset, length), colour);
    }
    else if (name == "fixed_width") fixed_width_ = !fixed_width_;
    else if (name == "flash") flash_ = !flash_;
    else if (name == "rainbow") rainbow_ = !rainbow_;
    else if (name == "character"){
        int id = 0;
        if (element.QueryIntAttribute("id", &id) == TIXML_SUCCESS)
            AddName(sources_.character_name(id), colour);
    }
    else if (name == "party"){
        int position = 0;
        if (element.QueryIntAttribute("pos", &position) == TIXML_SUCCESS)
            AddName(sources_.party_name(position), colour);
    }
    else if (name == "include"){
        const char* text = element.Attribute("name");
        if (text != nullptr) Parse(sources_.text(text), colour);
    }
    else if (name == "image"){
        const char* sprite = element.Attribute("sprite");
        TextChar character;
        if (sprite != nullptr && *sprite != '\0' && sources_.image(sprite, character))
            text_.push_back(character);
    }
    return colour;
}

const Ogre::ColourValue UiTextParser::TEXT_COLOURS[8] = {
  Ogre::ColourValue(0.6f, 0.6f, 0.6f), Ogre::ColourValue(0.0f, 0.0f, 1.0f),
  Ogre::ColourValue(1.0f, 0.0f, 0.0f), Ogre::ColourValue(1.0f, 0.2f, 0.8f),
  Ogre::ColourValue(0.0f, 1.0f, 0.0f), Ogre::ColourValue(0.0f, 1.0f, 0.8f),
  Ogre::ColourValue(1.0f, 1.0f, 0.4f), Ogre::ColourValue::White
};

bool UiTextParser::EffectColour(
  const TextChar& character, const unsigned int index, const unsigned int frame,
  Ogre::ColourValue& colour
){
    // ff7.exe 0x6dd82a: the counter is the number of times the window was drawn.
    colour = character.colour;
    const unsigned int step = frame >> 2;
    if (character.rainbow) colour = TEXT_COLOURS[(step - index) & 7];
    else if (character.flash && (step & 1) == 0){
        if (colour == TEXT_COLOURS[0]) return false;
        colour = TEXT_COLOURS[0];
    }
    return true;
}

Ogre::UTFString UiTextParser::FormatVariable(const Ogre::UTFString& value, const TextChar& mark){
    Ogre::UTFString shown = value;
    if (mark.variable_hex && !value.empty()){
        std::stringstream hex;
        hex << std::hex << std::uppercase << std::atoi(value.asUTF8_c_str());
        shown = hex.str();
    }
    while (shown.size() < mark.variable_width) shown = Ogre::UTFString(" ") + shown;
    return shown;
}

void UiTextParser::AddVariable(
  const Ogre::String& name, const Ogre::ColourValue& colour, const unsigned int width, const bool hex
){
    TextChar mark;
    mark.skip = true;
    mark.variable = name;
    mark.variable_width = width;
    mark.variable_hex = hex;
    mark.colour = colour;
    const Ogre::UTFString value = FormatVariable(sources_.variable(name), mark);
    mark.variable_len = value.size();
    Add(mark);
    AddString(value, colour);
}

void UiTextParser::AddName(const std::string& name, const Ogre::ColourValue& colour){
    for (const char letter : name){
        TextChar character;
        character.char_code = letter;
        character.colour = colour;
        Add(character);
    }
}

void UiTextParser::AddString(const Ogre::UTFString& string, const Ogre::ColourValue& colour){
    for (size_t i = 0; i < string.size(); ++ i){
        TextChar character;
        character.char_code = string[i];
        character.colour = colour;
        Add(character);
    }
}

void UiTextParser::Add(TextChar character){
    character.fixed_width = fixed_width_;
    character.flash = flash_;
    character.rainbow = rainbow_;
    text_.push_back(character);
}
