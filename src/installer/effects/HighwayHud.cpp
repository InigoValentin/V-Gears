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

#include <cstring>
#include <sstream>
#include <stdexcept>
#include "installer/effects/HighwayHud.h"
#include "installer/effects/X86Machine.h"

namespace HighwayHud{

    namespace{

        /** The code that is run. */
        const uint32_t SET_UP_GAUGES = 0x65840e;
        const uint32_t DRAW_GAUGE = 0x6587cf;
        const uint32_t DRAW_ARCADE = 0x658e49;
        /** Draws a picture (thiscall, 11 arguments), and a word such as READY (thiscall, 4 arguments). */
        const uint32_t DRAW_SPRITE = 0x65e25e;
        const uint32_t DRAW_SPRITE_ARGUMENTS = 11 * 4;
        const uint32_t DRAW_WORD = 0x65e461;
        const uint32_t DRAW_WORD_ARGUMENTS = 4 * 4;

        /** Operands of instructions of the code, where the numbers it uses are. */
        const uint32_t GAUGE_STATE = 0x6587df;
        const uint32_t GAUGE_STATE_SIZE = 0x6587fd;
        const uint32_t GAUGE_COUNT = 0x6586ef;
        const uint32_t SCORE = 0x658f71;
        const uint32_t BEST = 0x658ee5;
        const uint32_t GAME = 0x658e53;
        const uint32_t ARCADE_TEXTURES = 0x6582e5;
        const uint32_t ARCADE_TEXTURE_LAST = 0x6582d9;
        const uint32_t STORY_TEXTURES = 0x658312;
        const uint32_t STORY_TEXTURE_LAST = 0x658306;
        const uint32_t BLINK_CHANCE = 0x6586fd;
        const uint32_t BLINK_HEALTH = 0x65872d;
        const uint32_t BLINK_START = 0x65873d;
        const uint32_t FLASH = 0x651343;
        const uint32_t FLASH_FADE = 0x6587b8;

        /** Where the state of each gauge is: full health, health, flash and face. */
        const uint32_t STATE_FULL = 0;
        const uint32_t STATE_HEALTH = 2;
        const uint32_t STATE_FLASH = 8;
        const uint32_t STATE_FACE = 9;
        /** The offset of the game object that has the scale of the screen, and of that scale in it. */
        const uint32_t GAME_SCALE = 0xbc;
        const uint32_t SPRITES = 4;
        const uint32_t SPRITES_SCALE = 0xc;
        /** The health that the gauges are recorded with. */
        const uint16_t FULL_HEALTH = 1000;
        const size_t MAX_TEXTURES = 16;
        const size_t MAX_FLASH_FRAMES = 256;
        const unsigned int DIGITS = 10;
        const unsigned int DIGIT_FILL = 11111;

        uint8_t ReadByte(const ExeImage& exe, const uint32_t address){return exe.ReadDword(address) & 0xFF;}

        std::string ReadName(const ExeImage& exe, uint32_t address){
            std::string name;
            for (size_t i = 0; i < 16; ++ i, ++ address){
                const char c = static_cast<char>(ReadByte(exe, address));
                if (c == '\0' || c == '.') return name;
                name += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
            throw std::runtime_error("ff7.exe doesn't have the names of the textures of the chase");
        }

        std::vector<std::string> ReadNames(const ExeImage& exe, const uint32_t table, const uint32_t last){
            const uint32_t count = ReadByte(exe, last) + 1u;
            if (count > MAX_TEXTURES) throw std::runtime_error("ff7.exe has too many textures for the chase");
            std::vector<std::string> names;
            for (uint32_t i = 0; i < count; ++ i) names.push_back(ReadName(exe, exe.ReadDword(exe.ReadDword(table) + i * 4)));
            return names;
        }

        float ToFloat(const uint32_t value){
            float result = 0;
            std::memcpy(&result, &value, sizeof(result));
            return result;
        }

        /** Runs the code and keeps the pictures it draws. */
        class Recorder{
            public:

                explicit Recorder(const ExeImage& exe): exe_(exe), machine_(exe){
                    // The object of the code, with its list of textures, and the game, with the scale of the
                    // screen, which is 1 to keep the places in the screen of 320 x 240.
                    hud_ = X86Machine::SCRATCH;
                    const uint32_t sprites = hud_ + 0x1000;
                    const uint32_t game = hud_ + 0x2000;
                    machine_.WriteDword(hud_ + SPRITES, sprites);
                    machine_.WriteFloat(sprites + SPRITES_SCALE, 1);
                    machine_.WriteDword(exe.ReadDword(GAME), game);
                    machine_.WriteFloat(game + GAME_SCALE, 1);
                    machine_.Replace(DRAW_SPRITE, [this](){
                        Sprite sprite;
                        sprite.texture = static_cast<int>(machine_.GetArgument(0));
                        float* const values[] = {
                          &sprite.x, &sprite.y, &sprite.width, &sprite.height, &sprite.u, &sprite.v, &sprite.u_size,
                          &sprite.v_size
                        };
                        for (unsigned int i = 0; i < 8; ++ i) *values[i] = ToFloat(machine_.GetArgument(i + 1));
                        sprite.colour = machine_.GetArgument(9);
                        sprites_.push_back(sprite);
                        return 0u;
                    }, DRAW_SPRITE_ARGUMENTS);
                    machine_.Replace(DRAW_WORD, [](){return 0u;}, DRAW_WORD_ARGUMENTS);
                    Call(SET_UP_GAUGES, {});
                }

                /** Draws a gauge, with the health and the flash given, and the face. */
                std::vector<Sprite> Gauge(
                  const unsigned int gauge, const uint16_t health, const uint8_t flash, const uint8_t face
                ){
                    const uint32_t state = exe_.ReadDword(GAUGE_STATE) + gauge * ReadByte(exe_, GAUGE_STATE_SIZE);
                    machine_.WriteWord(state + STATE_FULL, FULL_HEALTH);
                    machine_.WriteWord(state + STATE_HEALTH, health);
                    machine_.WriteByte(state + STATE_FLASH, flash);
                    machine_.WriteByte(state + STATE_FACE, face);
                    return Call(DRAW_GAUGE, {gauge, flash, face});
                }

                /** Draws the arcade counters, showing a number in both. */
                std::vector<Sprite> Arcade(const uint32_t number){
                    machine_.WriteDword(hud_, 0);
                    machine_.WriteDword(exe_.ReadDword(SCORE), number);
                    machine_.WriteDword(exe_.ReadDword(BEST), number);
                    return Call(DRAW_ARCADE, {});
                }

            private:

                std::vector<Sprite> Call(const uint32_t address, const std::initializer_list<uint32_t>& arguments){
                    sprites_.clear();
                    machine_.SetRegister(1, hud_);
                    machine_.Call(address, arguments);
                    return sprites_;
                }

                const ExeImage& exe_;
                X86Machine machine_;
                uint32_t hud_ = 0;
                std::vector<Sprite> sprites_;
        };

        /** Splits the pictures of the arcade version into its two counters: each starts with its banner. */
        void ReadCounters(Recorder& recorder, Hud& hud){
            for (unsigned int digit = 0; digit < DIGITS; ++ digit){
                const std::vector<Sprite> sprites = recorder.Arcade(digit * DIGIT_FILL);
                size_t second = 1;
                while (second < sprites.size() && sprites[second].texture != sprites[0].texture) ++ second;
                if (second >= sprites.size() - 1 || second < 2)
                    throw std::runtime_error("ff7.exe doesn't draw the counters of the chase as expected");
                const std::vector<Sprite> best(sprites.begin() + 1, sprites.begin() + static_cast<long>(second));
                const std::vector<Sprite> score(sprites.begin() + static_cast<long>(second) + 1, sprites.end());
                hud.best.digits[digit] = {best[0].u, best[0].v};
                hud.score.digits[digit] = {score[0].u, score[0].v};
                if (digit > 0) continue;
                hud.best.banner = sprites[0];
                hud.best.places = best;
                hud.score.banner = sprites[second];
                hud.score.places = score;
            }
        }

        void WriteSprite(std::ostream& out, const Sprite& sprite){
            out << "{texture = " << sprite.texture + 1 << ", x = " << sprite.x << ", y = " << sprite.y
              << ", width = " << sprite.width << ", height = " << sprite.height << ", u = " << sprite.u
              << ", v = " << sprite.v << ", u_size = " << sprite.u_size << ", v_size = " << sprite.v_size << "}";
        }

        /** Colours are written as the ones of the texture times a number, 1 being 0x80. */
        void WriteColour(std::ostream& out, const uint32_t colour){
            out << "{" << ((colour >> 16) & 0xFF) / 128.0f << ", " << ((colour >> 8) & 0xFF) / 128.0f << ", "
              << (colour & 0xFF) / 128.0f << "}";
        }

        void WriteTextures(
          std::ostream& out, const char* name, const std::vector<std::string>& textures,
          const std::map<std::string, std::pair<int, int>>& sizes, const std::string& images
        ){
            out << "        " << name << " = {\n";
            for (const std::string& texture : textures){
                const auto size = sizes.find(texture);
                const std::pair<int, int> pixels = size == sizes.end() ? std::make_pair(0, 0) : size->second;
                out << "            {image = \"" << images << texture << ".png\", width = " << pixels.first
                  << ", height = " << pixels.second << "},\n";
            }
            out << "        },\n";
        }

        void WriteCounter(std::ostream& out, const char* name, const Counter& counter){
            out << "        " << name << " = {\n            banner = ";
            WriteSprite(out, counter.banner);
            out << ",\n            places = {\n";
            for (const Sprite& place : counter.places){
                out << "                ";
                WriteSprite(out, place);
                out << ",\n";
            }
            out << "            },\n            digits = {";
            for (size_t i = 0; i < counter.digits.size(); ++ i){
                out << (i > 0 ? ", " : "") << "[" << i << "] = {" << counter.digits[i].first << ", "
                  << counter.digits[i].second << "}";
            }
            out << "},\n        },\n";
        }
    }

    Hud Read(const ExeImage& exe){
        Hud hud;
        hud.story_textures = ReadNames(exe, STORY_TEXTURES, STORY_TEXTURE_LAST);
        hud.arcade_textures = ReadNames(exe, ARCADE_TEXTURES, ARCADE_TEXTURE_LAST);
        hud.blink_chance = static_cast<int>(exe.ReadDword(BLINK_CHANCE));
        hud.blink_health = ReadByte(exe, BLINK_HEALTH);
        hud.flash = ReadByte(exe, FLASH);
        hud.flash_fade = ReadByte(exe, FLASH_FADE);
        const uint8_t faces = ReadByte(exe, BLINK_START);
        Recorder recorder(exe);
        for (unsigned int index = 0; index < ReadByte(exe, GAUGE_COUNT); ++ index){
            // A gauge draws the portrait, the frame and the bar, which isn't drawn without health.
            Gauge gauge;
            for (uint8_t face = 1; face <= faces; ++ face){
                const std::vector<Sprite> sprites = recorder.Gauge(index, FULL_HEALTH, 0, face);
                if (sprites.size() != 3) throw std::runtime_error("ff7.exe doesn't draw the gauges of the chase as expected");
                gauge.faces.push_back(sprites[0]);
                gauge.frame = sprites[1];
                gauge.bar = sprites[2];
            }
            const std::vector<Sprite> dead = recorder.Gauge(index, 0, 0, 1);
            if (dead.size() != 2) throw std::runtime_error("ff7.exe draws a bar without health in the chase");
            gauge.dead_colour = dead[0].colour;
            // The colours of the bar, each frame after a hit, as the flash fades to nothing.
            int flash = hud.flash;
            for (size_t frame = 0; frame < MAX_FLASH_FRAMES && flash > 0; ++ frame){
                gauge.flash_colours.push_back(recorder.Gauge(index, FULL_HEALTH, static_cast<uint8_t>(flash), 1)[2].colour);
                flash = static_cast<uint8_t>(flash - hud.flash_fade);
            }
            hud.gauges.push_back(gauge);
        }
        if (hud.gauges.empty()) throw std::runtime_error("ff7.exe has no gauges for the chase");
        hud.bar_length = static_cast<int>(hud.gauges[0].bar.width) + 1;
        ReadCounters(recorder, hud);
        return hud;
    }

    std::string ToLua(
      const Hud& hud, const std::map<std::string, std::pair<int, int>>& sizes, const std::string& images
    ){
        std::ostringstream out;
        out << "{\n";
        WriteTextures(out, "story_textures", hud.story_textures, sizes, images);
        WriteTextures(out, "arcade_textures", hud.arcade_textures, sizes, images);
        out << "        bar_length = " << hud.bar_length << ",\n        blink_chance = " << hud.blink_chance
          << ",\n        blink_health = " << hud.blink_health << ",\n        gauges = {\n";
        for (size_t i = 0; i < hud.gauges.size(); ++ i){
            const Gauge& gauge = hud.gauges[i];
            out << "            [" << i << "] = {\n                faces = {\n";
            for (const Sprite& face : gauge.faces){
                out << "                    ";
                WriteSprite(out, face);
                out << ",\n";
            }
            out << "                },\n                colour = ";
            WriteColour(out, gauge.faces.empty() ? 0 : gauge.faces[0].colour);
            out << ",\n                dead_colour = ";
            WriteColour(out, gauge.dead_colour);
            out << ",\n                frame = ";
            WriteSprite(out, gauge.frame);
            out << ",\n                frame_colour = ";
            WriteColour(out, gauge.frame.colour);
            out << ",\n                bar = ";
            WriteSprite(out, gauge.bar);
            out << ",\n                bar_colour = ";
            WriteColour(out, gauge.bar.colour);
            out << ",\n                flash_colours = {";
            for (size_t c = 0; c < gauge.flash_colours.size(); ++ c){
                if (c > 0) out << ", ";
                WriteColour(out, gauge.flash_colours[c]);
            }
            out << "},\n            },\n";
        }
        out << "        },\n";
        WriteCounter(out, "best", hud.best);
        WriteCounter(out, "score", hud.score);
        out << "    }";
        return out.str();
    }
}
