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
#include <cstring>
#include <sstream>
#include <stdexcept>
#include "installer/effects/ChocoboHud.h"
#include "installer/effects/X86Machine.h"

namespace ChocoboHud{

    namespace{

        /** The code that is run. */
        const uint32_t INIT_RACE = 0x761cad;
        const uint32_t DRAW_HUD = 0x764460;
        const uint32_t SET_UP_SCREEN = 0x7634d0;
        const uint32_t SET_UP_SCREEN_MODE = 2;
        /** The board of prizes: the function that makes it, the one that draws it and what its cells have. */
        const uint32_t MAKE_BOARD = 0x76d45e;
        const uint32_t DRAW_BOARD = 0x76ee0d;
        const uint32_t BOARD_CLASS = 0xe62718;
        /** The racers that the board draws in the order they finished: their place (from 1) and the other one. */
        const uint32_t BOARD_RACER_SOUND = 0x76f5cb;
        /** The state of the race (the results screen is 5), the lines of the prizes and the two markers of the results. */
        const uint32_t STATE = 0xe2cd28;
        const uint32_t STATE_RESULTS = 5;
        const uint32_t RESULTS_FLUSH = 0x76f61a;
        const uint32_t RESULTS_PRESENT = 0x77147a;
        const uint32_t BOARD_PRIZE_LINES = 0xe64928;
        const uint32_t BOARD_MARKERS = 0xe644dc;
        const uint32_t BOARD_MARKER_2 = 0xe64da4;
        /** Where the picture of the first of the two numbers is in the screen of the results. */
        const size_t RESULTS_NUMBER = 50;
        const uint32_t BOARD_PLACE = 0xe627b0;
        const uint32_t BOARD_NUMBER = 0xe627d2;
        const uint32_t BOARD_RACER_SIZE = 0xa4;
        const size_t BOARD_CELL_PICTURES = 30;
        /**
         * What the screen of the bets has around the board: the function that sets its tables up (the video mode and
         * the kind of screen are its arguments), the function that changes the video mode, the tables of pictures
         * that it sets (the panels, the texts and the numbers of the racers) and the records of the background,
         * which are the arguments of the pushes at the start of the drawing, and the function that sets up a picture.
         */
        const uint32_t SCREEN_SETUP = 0x7634d0;
        const uint32_t SCREEN_MODE = 0x763696;
        const uint32_t SCREEN_PANELS = 0xe2d08c;
        const uint32_t SCREEN_TEXTS = 0xe2d084;
        const uint32_t SCREEN_TEXT_COUNT = 0xe2d078;
        const uint32_t SCREEN_NUMBERS = 0xe2d094;
        const uint32_t SCREEN_BACKGROUND_PUSH = 0x76cb71;
        const uint32_t SCREEN_BACKGROUND_PUSH_2 = 0x76cb7e;
        const uint32_t SCREEN_PICTURE = 0x770552;
        const uint32_t SCREEN_NUMBER_DRAW = 0xe2d0a4;
        const unsigned int SCREEN_PANEL_COUNT = 10;
        const unsigned int SCREEN_NUMBER_COUNT = 6;
        const uint32_t SPRITE_RECORD_SIZE = 0x48;
        /** The first cell of the board, its state when it has a bet, and the bytes of the bet (3 is set when it has). */
        const uint32_t BOARD_CELLS = 0xe62650;
        const uint16_t BOARD_STATE_MARKED = 1;
        /** The state of the cell that won, and the value of its counter when the animation is over. */
        const uint16_t BOARD_STATE_WON = 2;
        const unsigned int BOARD_WON_COUNTER = 16;
        const uint32_t BOARD_CELL_MARK = 3;
        const uint32_t BOARD_CELL_BET = 7;
        /** The counter of the board: some of its frames write to the race data, which is not there. */
        const uint32_t BOARD_COUNTER = 0xe64d98;
        /** Draws a picture tinted, and the one that does it when the screen is filtered (cdecl, the record). */
        const uint32_t DRAW_TINTED = 0x770a4f;
        const uint32_t DRAW_FILTERED = 0x770de5;
        /** Plays a sound or music (cdecl), and a random number. */
        const uint32_t SOUND = 0x736f40;
        const uint32_t RANDOM = 0x7a49c0;
        /** Draws a picture, and a rectangle of one colour (cdecl, the record of the picture). */
        const uint32_t DRAW_SPRITE = 0x770619;
        const uint32_t DRAW_PLAIN = 0x770980;
        /** Loads a texture (cdecl, 5 arguments); the name is the fourth. */
        const uint32_t LOAD_TEXTURE = 0x670a6f;
        const uint32_t LOAD_TEXTURE_NAME = 3;
        /** What the race does besides the pictures: the models, the sounds, the track, the cameras... Not needed. */
        const uint32_t SKIPPED[] = {
          0x763696, 0x673d06, 0x765360, 0x673c7e, 0x673d79, 0x766110, 0x765ad0, 0x661436, 0x6614dc, 0x7634c6, 0x76272e,
          0x7643df, 0x7621cf, 0x675c8b
        };

        /** The state of the race that the code reads. */
        const uint32_t RACE_DATA = 0xe626d8;
        const uint32_t CAMERA_DATA = 0xe62714;
        const uint32_t CAMERA_EVENTS = 0x96b7e0;
        const uint32_t MANUAL = 0xe62710;
        const uint32_t MANUAL_LOADS = 0xe2cd2c;
        /** The class of the race that the loader of the textures reads, 0 to 3, and the one the board reads. */
        const uint32_t RACE_CLASS = 0xe2cd30;
        const uint32_t PLAYERS = 0xe626e0;
        const uint32_t STARTED = 0xe62620;
        const uint32_t PLAYER_RACER = 0xe62c0c;
        const uint32_t CLOCK = 0xe62600;
        const uint32_t RACERS = 0xe62740;
        const uint32_t RACER_SIZE = 0xa4;
        const unsigned int RACER_COUNT = 6;
        /** What the code reads in a racer. */
        const uint32_t RACER_X = 0x10;
        const uint32_t RACER_Z = 0x14;
        const uint32_t RACER_TIRED = 0x48;
        const uint32_t RACER_FINISHED = 0x7e;
        const uint32_t RACER_SEQUENCE = 0x60;
        const uint32_t RACER_STAMINA = 0x68;
        const uint32_t RACER_STAMINA_MAX = 0x6c;
        const uint32_t RACER_PLACE_FINISHED = 0x70;
        const uint32_t RACER_PLACE = 0x82;
        const uint32_t RACER_PLACE_2 = 0x80;
        const uint32_t RACER_LOOK = 0x92;
        /** Sets the palette of the head of each racer; the colour of the chocobo of the player is a byte of the save. */
        const uint32_t SET_PALETTES = 0x765069;
        const uint32_t PALETTES = 0xe62e08;
        const uint32_t PLAYER_COLOUR = 0xdb20d5;
        const unsigned int PLAYER_COLOURS = 5;
        /** The bits of the clock that make the stamina flicker and the dot of the player flash. */
        const uint32_t CLOCK_FLICKER = 4;
        const uint32_t CLOCK_FLASH = 8;
        /** The places of the racers in the scenes, as steps. */
        const int STEP_X = 6500;
        const int STEP_Z = 6100;
        const int STAMINA = 4000;

        float ToFloat(const uint32_t value){
            float result = 0;
            std::memcpy(&result, &value, sizeof(result));
            return result;
        }

        /** Runs the code and keeps the pictures it draws. */
        class Recorder{
            public:

                /** @param manual True to have the textures and the pictures of the player steering. */
                Recorder(const ExeImage& exe, const bool manual, const bool board, const unsigned int race_class):
                  machine_(exe), manual_(manual), race_class_(race_class){
                    if (board){
                        // The board plays sounds and picks its prizes at random.
                        machine_.Replace(SOUND, [](){return 0u;}, 0);
                        // The sound of the position of each racer, and the change of the video mode of the screens.
                        // It writes a line of text with the font of the race: (text, colour, x, y).
                        machine_.Replace(BOARD_RACER_SOUND, [this](){Write(); return 0u;}, 0);
                        machine_.Replace(SCREEN_MODE, [](){return 0u;}, 0);
                        // The end of the frame of the results: the code that puts it on the screen.
                        machine_.Replace(RESULTS_FLUSH, [](){return 0u;}, 0);
                        machine_.Replace(RESULTS_PRESENT, [](){return 0u;}, 0);
                        machine_.Replace(RANDOM, [this](){
                            seed_ = seed_ * 1103515245u + 12345u;
                            return (seed_ >> 16) & 0x7fffu;
                        }, 0);
                    }
                    machine_.Replace(DRAW_TINTED, [this](){Keep(machine_.GetArgument(0), false, true); return 0u;}, 0);
                    machine_.Replace(DRAW_FILTERED, [](){return 0u;}, 0);
                    machine_.Replace(DRAW_SPRITE, [this](){Keep(machine_.GetArgument(0), false); return 0u;}, 0);
                    machine_.Replace(DRAW_PLAIN, [this](){Keep(machine_.GetArgument(0), true); return 0u;}, 0);
                    machine_.Replace(LOAD_TEXTURE, [this](){return Load();}, 0);
                    machine_.Call(SET_UP_SCREEN, {0, SET_UP_SCREEN_MODE});
                    machine_.WriteDword(RACE_DATA, X86Machine::SCRATCH);
                    for (const uint32_t address : SKIPPED) machine_.Replace(address, [](){return 0u;}, 0);
                    // The race is started with its data empty: the picture of the textures and of the map are set up.
                    machine_.WriteDword(MANUAL_LOADS, manual ? 0xFFFFFFFFu : 0);
                    machine_.WriteDword(RACE_CLASS, race_class);
                    machine_.WriteDword(X86Machine::SCRATCH + 0x20000, 0);
                    machine_.WriteDword(CAMERA_DATA, X86Machine::SCRATCH + 0x30000);
                    machine_.WriteDword(X86Machine::SCRATCH + 0x30038, CAMERA_EVENTS);
                    machine_.Call(INIT_RACE, {X86Machine::SCRATCH + 0x20100, X86Machine::SCRATCH + 0x20000});
                }

                const std::map<int, std::string>& Textures() const{return textures_;}

                /** Makes the board of prizes (the prizes are picked at random, with the first class of race). */
                void MakeBoard(){
                    machine_.WriteDword(MANUAL, 0xFFFFFFFFu);
                    machine_.WriteDword(BOARD_CLASS, race_class_);
                    machine_.Call(MAKE_BOARD, {});
                }

                /**
                 * Draws the board with the first cell with a bet, and says which one it is (from 0 for the first of
                 * the three bets of a player).
                 *
                 * @return The tile that a cell with a bet has, and then the badge of the bet.
                 */
                Scene DrawCell(unsigned s, unsigned counter, unsigned face, unsigned mark, unsigned bet){
                    const uint32_t cell = BOARD_CELLS;
                    machine_.WriteWord(cell, s);
                    machine_.WriteByte(cell + 2, counter);
                    machine_.WriteByte(cell + 3, mark);
                    machine_.WriteByte(cell + 4, face);
                    machine_.WriteByte(cell + 5, 1);
                    machine_.WriteByte(cell + 7, bet);
                    Scene scene = DrawBoard();
                    machine_.WriteWord(cell, 0);
                    machine_.WriteByte(cell + 2, 0);
                    machine_.WriteByte(cell + 3, 0);
                    machine_.WriteByte(cell + 4, 0);
                    machine_.WriteByte(cell + 5, 0);
                    return scene;
                }

                Scene DrawMarked(const unsigned int bet){
                    const uint32_t cell = BOARD_CELLS;
                    machine_.WriteWord(cell, BOARD_STATE_MARKED);
                    machine_.WriteByte(cell + BOARD_CELL_MARK, 1);
                    machine_.WriteByte(cell + BOARD_CELL_BET, static_cast<uint8_t>(bet));
                    Scene scene = DrawBoard();
                    machine_.WriteWord(cell, 0);
                    machine_.WriteByte(cell + BOARD_CELL_MARK, 0);
                    Scene result;
                    // The first picture is the tile, the second the racers and the third the badge.
                    if (scene.sprites.size() >= 3){
                        result.sprites.push_back(scene.sprites[0]);
                        result.sprites.push_back(scene.sprites[2]);
                    }
                    return result;
                }

                /**
                 * Draws the screen around the board: the background, the panels, the texts on them, and the pictures
                 * of the numbers of the racers (in another scene).
                 */
                Scene DrawScreen(Scene& numbers){
                    scene_ = Scene();
                    // The screen of the high resolution, which is the one with the textures that the race loads.
                    machine_.Call(SCREEN_SETUP, {0, 2});
                    for (const uint32_t push : {SCREEN_BACKGROUND_PUSH, SCREEN_BACKGROUND_PUSH_2}){
                        const uint32_t record = machine_.ReadDword(push);
                        machine_.Call(SCREEN_PICTURE, {record});
                        Keep(record, false);
                    }
                    const uint32_t panels = machine_.ReadDword(SCREEN_PANELS);
                    for (unsigned int i = 0; i < SCREEN_PANEL_COUNT; ++ i) Keep(panels + i * SPRITE_RECORD_SIZE, false);
                    const uint32_t texts = machine_.ReadDword(SCREEN_TEXTS);
                    const uint32_t text_count = machine_.ReadDword(SCREEN_TEXT_COUNT);
                    for (unsigned int i = 0; i < text_count; ++ i) Keep(texts + i * SPRITE_RECORD_SIZE, false);
                    Scene result = scene_;
                    scene_ = Scene();
                    const uint32_t digits = machine_.ReadDword(SCREEN_NUMBERS);
                    for (unsigned int i = 0; i < SCREEN_NUMBER_COUNT; ++ i) Keep(digits + i * SPRITE_RECORD_SIZE, false);
                    numbers = scene_;
                    return result;
                }

                /**
                 * Draws the digits that the screen writes its numbers with (the money, the top speed and the
                 * stamina), as the function of the program that writes a number does, one picture for each digit.
                 */
                Scene DrawDigits(){
                    scene_ = Scene();
                    const uint32_t draw = machine_.ReadDword(SCREEN_NUMBER_DRAW);
                    for (unsigned int digit = 0; digit < 10; ++ digit) machine_.Call(draw, {digit, 0, 0});
                    return scene_;
                }

                /**
                 * Draws the board with a racer that has come in a place, and the others not.
                 *
                 * @return The picture that the board draws for it, in the column of the order of the racers.
                 */
                Sprite DrawFinished(const unsigned int racer, const unsigned int place){
                    for (unsigned int i = 0; i < RACER_COUNT; ++ i){
                        machine_.WriteWord(BOARD_PLACE + i * BOARD_RACER_SIZE, i == racer ? place + 1 : 0);
                        machine_.WriteWord(BOARD_NUMBER + i * BOARD_RACER_SIZE, static_cast<uint16_t>(i));
                    }
                    const Scene scene = DrawBoard();
                    // After the cells, which are the first 30 pictures.
                    if (scene.sprites.size() <= BOARD_CELL_PICTURES){
                        throw std::runtime_error("ff7.exe doesn't draw the order of the racers as expected");
                    }
                    return scene.sprites[BOARD_CELL_PICTURES];
                }

                /**
                 * Draws the screen of the results: the board with the screen of the end of the race over it, and the
                 * names of the three prizes.
                 */
                Scene DrawResults(const uint32_t pair_number = 0){
                    machine_.WriteDword(STATE, STATE_RESULTS);
                    machine_.WriteDword(BOARD_PRIZE_LINES, 0);
                    machine_.WriteDword(BOARD_PRIZE_LINES + 4, 1);
                    machine_.WriteDword(BOARD_PRIZE_LINES + 8, 2);
                    // The numbers of the two racers that came first, in the title.
                    machine_.WriteDword(BOARD_MARKERS, pair_number);
                    machine_.WriteDword(BOARD_MARKER_2, pair_number);
                    scene_ = Scene();
                    machine_.WriteDword(PLAYERS, 1);
                    machine_.WriteDword(STARTED, 1);
                    // After the frames in which the board changes.
                    machine_.WriteDword(BOARD_COUNTER, 0x200);
                    machine_.Call(DRAW_BOARD, {});
                    machine_.WriteDword(STATE, 1);
                    return scene_;
                }

                /** Draws the board. */
                Scene DrawBoard(){
                    scene_ = Scene();
                    machine_.WriteDword(PLAYERS, 1);
                    machine_.WriteDword(STARTED, 1);
                    machine_.WriteDword(BOARD_COUNTER, 0);
                    machine_.Call(DRAW_BOARD, {});
                    return scene_;
                }

                /** The palettes of the heads of the racers when the chocobo of the player has a colour. */
                std::vector<int> Palettes(const unsigned int colour){
                    machine_.WriteByte(PLAYER_COLOUR, static_cast<uint8_t>(colour));
                    machine_.Call(SET_PALETTES, {});
                    std::vector<int> palettes;
                    for (unsigned int i = 0; i < RACER_COUNT; ++ i)
                        palettes.push_back(static_cast<int>(machine_.ReadDword(PALETTES + i * 4)));
                    return palettes;
                }

                /** Draws the race with the racers in the places 1 to 6 in order. */
                Scene Draw(
                  const int stamina, const bool tired, const uint32_t clock, const bool sequence, const bool finished = false
                ){
                    scene_ = Scene();
                    machine_.WriteDword(MANUAL, manual_ ? 0xFFFFFFFFu : 0);
                    machine_.WriteDword(PLAYERS, 1);
                    machine_.WriteDword(STARTED, 1);
                    machine_.WriteDword(PLAYER_RACER, 0);
                    machine_.WriteDword(CLOCK, clock);
                    for (unsigned int i = 0; i < RACER_COUNT; ++ i){
                        const uint32_t racer = RACERS + i * RACER_SIZE;
                        for (const uint32_t field : {RACER_PLACE, RACER_LOOK, RACER_PLACE_FINISHED, RACER_PLACE_2})
                            machine_.WriteWord(racer + field, static_cast<uint16_t>(i));
                        machine_.WriteWord(racer + RACER_X, static_cast<uint16_t>(STEP_X * i));
                        machine_.WriteWord(racer + RACER_Z, static_cast<uint16_t>(STEP_Z * i));
                        machine_.WriteWord(racer + RACER_TIRED, tired ? 1 : 0);
                        machine_.WriteWord(racer + RACER_FINISHED, finished ? 1 : 0);
                        machine_.WriteWord(racer + RACER_SEQUENCE, sequence ? 1 : 0);
                        machine_.WriteDword(racer + RACER_STAMINA, static_cast<uint32_t>(stamina));
                        machine_.WriteDword(racer + RACER_STAMINA_MAX, STAMINA);
                    }
                    machine_.Call(DRAW_HUD, {});
                    return scene_;
                }

            private:

                uint32_t Load(){
                    const uint32_t name = machine_.GetArgument(LOAD_TEXTURE_NAME);
                    const int slot = static_cast<int>(machine_.ReadDword(LOADING_SLOT));
                    // A texture with no name is one that the race draws itself.
                    if (name == 0) return 0;
                    std::string text;
                    for (uint32_t address = name; machine_.ReadByte(address) != 0 && text.size() < 16; ++ address){
                        const char c = static_cast<char>(machine_.ReadByte(address));
                        if (c == '.') break;
                        text += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
                    }
                    textures_[slot] = text;
                    return X86Machine::SCRATCH + 0x40000 + 0x200 * static_cast<uint32_t>(textures_.size());
                }

                /** Keeps a line of text. */
                void Write(){
                    Text text;
                    const uint32_t address = machine_.GetArgument(0);
                    for (uint32_t i = 0; i < 20; ++ i){
                        const uint8_t code = machine_.ReadByte(address + i);
                        if (code == 0xff) break;
                        // The code is the letter in ASCII less 0x20, and 0 is a space.
                        text.text += static_cast<char>(code + 0x20);
                    }
                    text.colour = static_cast<int>(machine_.GetArgument(1));
                    text.x = static_cast<float>(static_cast<int32_t>(machine_.GetArgument(2)));
                    text.y = static_cast<float>(static_cast<int32_t>(machine_.GetArgument(3)));
                    scene_.texts.push_back(text);
                }

                void Keep(const uint32_t record, const bool plain, const bool tinted = false){
                    Sprite sprite;
                    if (tinted){
                        // The three bytes after the slot are doubled (up to 255) to be the colour that is drawn.
                        sprite.tinted = true;
                        for (uint32_t c = 0; c < 3; ++ c)
                            sprite.tint[c] = std::min(255u, machine_.ReadByte(record + 4 + c) * 2u) / 255.0f;
                    }
                    sprite.slot = static_cast<int>(machine_.ReadDword(record + SPRITE_SLOT));
                    sprite.plain = plain;
                    sprite.x = static_cast<int16_t>(machine_.ReadWord(record + SPRITE_X));
                    sprite.y = static_cast<int16_t>(machine_.ReadWord(record + SPRITE_Y));
                    sprite.width = static_cast<float>(static_cast<int32_t>(machine_.ReadDword(record + SPRITE_WIDTH)));
                    sprite.height = static_cast<float>(static_cast<int32_t>(machine_.ReadDword(record + SPRITE_HEIGHT)));
                    sprite.u = ToFloat(machine_.ReadDword(record + SPRITE_U));
                    sprite.v = ToFloat(machine_.ReadDword(record + SPRITE_V));
                    sprite.u_size = ToFloat(machine_.ReadDword(record + SPRITE_U_SIZE));
                    sprite.v_size = ToFloat(machine_.ReadDword(record + SPRITE_V_SIZE));
                    sprite.colour = machine_.ReadDword(record + SPRITE_COLOUR);
                    sprite.palette = machine_.ReadByte(record + SPRITE_PALETTE);
                    scene_.sprites.push_back(sprite);
                }

                /** Where the number of the texture being loaded is. */
                static const uint32_t LOADING_SLOT = 0xe643f4;
                /** Where the record of a picture has what the code draws. */
                static const uint32_t SPRITE_SLOT = 0x0;
                static const uint32_t SPRITE_COLOUR = 0x4;
                static const uint32_t SPRITE_U = 0xc;
                static const uint32_t SPRITE_V = 0x10;
                static const uint32_t SPRITE_PALETTE = 0x30;
                static const uint32_t SPRITE_X = 0x14;
                static const uint32_t SPRITE_Y = 0x16;
                static const uint32_t SPRITE_WIDTH = 0x28;
                static const uint32_t SPRITE_HEIGHT = 0x2c;
                static const uint32_t SPRITE_U_SIZE = 0x34;
                static const uint32_t SPRITE_V_SIZE = 0x38;

                X86Machine machine_;
                uint32_t seed_ = 12345;
                bool manual_;
                unsigned int race_class_ = 0;
                std::map<int, std::string> textures_;
                Scene scene_;
        };

        void WriteSprite(std::ostream& out, const Hud& hud, const Sprite& sprite){
            out << "{slot = " << sprite.slot << ", x = " << sprite.x << ", y = " << sprite.y << ", width = "
              << sprite.width << ", height = " << sprite.height;
            if (sprite.plain){
                out << ", colour = {" << ((sprite.colour >> 16) & 0xFF) / 255.0f << ", "
                  << ((sprite.colour >> 8) & 0xFF) / 255.0f << ", " << (sprite.colour & 0xFF) / 255.0f << "}";
            }
            else{
                out << ", u = " << sprite.u << ", v = " << sprite.v << ", u_size = " << sprite.u_size << ", v_size = "
                  << sprite.v_size << ", palette = " << sprite.palette;
                if (sprite.tinted){
                    out << ", tint = {" << sprite.tint[0] << ", " << sprite.tint[1] << ", " << sprite.tint[2] << "}";
                }
            }
            out << "}";
            (void) hud;
        }

        void WriteScene(std::ostream& out, const Hud& hud, const char* name, const Scene& scene){
            out << "        " << name << " = {\n";
            for (const Sprite& sprite : scene.sprites){
                out << "            ";
                WriteSprite(out, hud, sprite);
                out << ",\n";
            }
            out << "        },\n";
        }
    }

    Hud Read(const ExeImage& exe, const unsigned int race_class){
        Hud hud;
        hud.step_x = STEP_X;
        hud.step_z = STEP_Z;
        Recorder automatic(exe, false, false, race_class);
        hud.automatic = automatic.Draw(STAMINA / 2, false, 0, false);
        hud.textures = automatic.Textures();
        Recorder manual(exe, true, false, race_class);
        hud.manual = manual.Draw(STAMINA, false, 0, false);
        hud.manual_empty = manual.Draw(0, false, 0, false);
        hud.manual_tired = manual.Draw(STAMINA / 2, true, CLOCK_FLICKER, false);
        hud.manual_flash = manual.Draw(STAMINA, false, CLOCK_FLASH, false);
        hud.manual_sequence = manual.Draw(STAMINA, false, 0, true);
        hud.manual_finished = manual.Draw(STAMINA, false, 0, false, true);
        for (const auto& texture : manual.Textures()) hud.textures[texture.first] = texture.second;
        Recorder board(exe, true, true, race_class);
        board.MakeBoard();
        hud.board = board.DrawBoard();
        hud.board_screen = board.DrawScreen(hud.board_digits);
        hud.board_font = board.DrawDigits();
        hud.board_results = board.DrawResults();
        // The picture of the number of a racer in the title of the results.
        for (unsigned int racer = 0; racer < RACER_COUNT; ++ racer){
            const Scene numbers = board.DrawResults(racer);
            if (numbers.sprites.size() <= RESULTS_NUMBER) throw std::runtime_error("ff7.exe doesn't draw the results as expected");
            hud.board_pair_numbers.sprites.push_back(numbers.sprites[RESULTS_NUMBER]);
        }
        // The column of the order of the racers has a picture for each racer and a place for each place.
        for (unsigned int racer = 0; racer < RACER_COUNT; ++ racer)
            hud.board_numbers.sprites.push_back(board.DrawFinished(racer, 0));
        for (unsigned int place = 0; place < RACER_COUNT; ++ place)
            hud.board_places.sprites.push_back(board.DrawFinished(0, place));
        for (unsigned int bet = 0; bet < 3; ++ bet){
            const Scene marked = board.DrawMarked(bet);
            if (marked.sprites.size() < 2) throw std::runtime_error("ff7.exe doesn't draw the bets as expected");
            if (bet == 0) hud.board_marked.sprites.push_back(marked.sprites[0]);
            hud.board_marked.sprites.push_back(marked.sprites[1]);
            // The cell that won: the tile and the badge when the cell has come up at the end of its animation.
            const Scene won = board.DrawCell(BOARD_STATE_WON, BOARD_WON_COUNTER, 0, 1, bet);
            if (won.sprites.size() < 3) throw std::runtime_error("ff7.exe doesn't draw the winner as expected");
            if (bet == 0) hud.board_winner.sprites.push_back(won.sprites[0]);
            hud.board_winner.sprites.push_back(won.sprites[2]);
        }
        hud.palettes = automatic.Palettes(0);
        for (unsigned int colour = 0; colour < PLAYER_COLOURS; ++ colour)
            hud.player_palettes.push_back(manual.Palettes(colour).front());
        if (hud.automatic.sprites.size() < RACER_COUNT || hud.manual.sprites.size() <= hud.automatic.sprites.size()
          || hud.manual_tired.sprites.empty() || hud.textures.empty()){
            throw std::runtime_error("ff7.exe doesn't draw the chocobo race as expected");
        }
        return hud;
    }

    std::string ToLua(const Hud& hud, const std::map<std::string, std::pair<int, int>>& sizes, const std::string& images){
        std::ostringstream out;
        out << "{\n        textures = {\n";
        for (const auto& texture : hud.textures){
            const auto size = sizes.find(texture.second);
            const std::pair<int, int> pixels = size == sizes.end() ? std::make_pair(0, 0) : size->second;
            out << "            [" << texture.first << "] = {image = \"" << images << texture.second << ".png\", width = "
              << pixels.first << ", height = " << pixels.second << "},\n";
        }
        out << "        },\n        palettes = {";
        for (const int palette : hud.palettes) out << palette << ", ";
        out << "},\n        player_palettes = {";
        for (const int palette : hud.player_palettes) out << palette << ", ";
        out << "},\n        step_x = " << hud.step_x << ",\n        step_z = " << hud.step_z << ",\n";
        WriteScene(out, hud, "automatic", hud.automatic);
        WriteScene(out, hud, "manual", hud.manual);
        WriteScene(out, hud, "manual_empty", hud.manual_empty);
        WriteScene(out, hud, "manual_tired", hud.manual_tired);
        WriteScene(out, hud, "manual_flash", hud.manual_flash);
        WriteScene(out, hud, "manual_sequence", hud.manual_sequence);
        WriteScene(out, hud, "manual_finished", hud.manual_finished);
        WriteScene(out, hud, "board", hud.board);
        WriteScene(out, hud, "board_marked", hud.board_marked);
        WriteScene(out, hud, "board_winner", hud.board_winner);
        WriteScene(out, hud, "board_numbers", hud.board_numbers);
        WriteScene(out, hud, "board_places", hud.board_places);
        WriteScene(out, hud, "board_screen", hud.board_screen);
        WriteScene(out, hud, "board_digits", hud.board_digits);
        WriteScene(out, hud, "board_font", hud.board_font);
        WriteScene(out, hud, "board_results", hud.board_results);
        WriteScene(out, hud, "board_pair_numbers", hud.board_pair_numbers);
        out << "    }";
        return out.str();
    }
}
