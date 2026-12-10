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

#ifdef __ANDROID__

#include "app/AndroidMessage.h"
#include <algorithm>
#include <cstdint>
#include <sstream>
#include <vector>
#include <sys/stat.h>
#include <ft2build.h>
#include FT_FREETYPE_H

namespace{

    struct Glyph{
        int advance = 0;
        int left = 0;
        int top = 0;
        int width = 0;
        int rows = 0;
        std::vector<uint8_t> pixels;
    };

    /**
     * Draws text lines on a buffer of 32 bit pixels.
     */
    class Painter{

        public:

            Painter(FT_Face face, uint32_t* pixels, int width, int height, int stride):
              face_(face), pixels_(pixels), width_(width), height_(height), stride_(stride){}

            void SetSize(int pixels){FT_Set_Pixel_Sizes(face_, 0, pixels); size_ = pixels;}

            int LineHeight() const{return size_ * 13 / 10;}

            int TextWidth(const std::string& text){
                int width = 0;
                for (unsigned char c : text){
                    if (FT_Load_Char(face_, c, FT_LOAD_DEFAULT) == 0) width += face_->glyph->advance.x >> 6;
                }
                return width;
            }

            /**
             * Wraps a text at the width, and keeps the lines that it has.
             */
            std::vector<std::string> Wrap(const std::string& text, int max_width){
                std::vector<std::string> lines;
                std::istringstream paragraphs(text);
                std::string paragraph;
                while (std::getline(paragraphs, paragraph)){
                    std::istringstream words(paragraph);
                    std::string word, line;
                    while (words >> word){
                        // A word that doesn't fit in a line (a path) is split.
                        while (TextWidth(word) > max_width && word.size() > 1){
                            size_t length = word.size() - 1;
                            while (length > 1 && TextWidth(word.substr(0, length)) > max_width) -- length;
                            if (!line.empty()) lines.push_back(line);
                            lines.push_back(word.substr(0, length));
                            line.clear();
                            word = word.substr(length);
                        }
                        const std::string attempt = line.empty() ? word : line + " " + word;
                        if (!line.empty() && TextWidth(attempt) > max_width){
                            lines.push_back(line);
                            line = word;
                        }
                        else line = attempt;
                    }
                    lines.push_back(line);
                }
                return lines;
            }

            /**
             * Draws a line with its baseline at y, starting at x. Light on dark.
             */
            void Draw(const std::string& text, int x, int y){
                for (unsigned char c : text){
                    if (FT_Load_Char(face_, c, FT_LOAD_RENDER) != 0) continue;
                    const FT_GlyphSlot slot = face_->glyph;
                    for (unsigned row = 0; row < slot->bitmap.rows; ++ row){
                        const int py = y - slot->bitmap_top + int(row);
                        if (py < 0 || py >= height_) continue;
                        for (unsigned column = 0; column < slot->bitmap.width; ++ column){
                            const int px = x + slot->bitmap_left + int(column);
                            if (px < 0 || px >= width_) continue;
                            const unsigned coverage = slot->bitmap.buffer[row * slot->bitmap.pitch + column];
                            // The background is the colour (16, 16, 24) and the text (240, 240, 240).
                            const unsigned r = (16 * (255 - coverage) + 240 * coverage) / 255;
                            const unsigned b = (24 * (255 - coverage) + 240 * coverage) / 255;
                            // The pixels are R, G, B, A in memory.
                            pixels_[py * stride_ + px] = 0xFF000000u | (b << 16) | (r << 8) | r;
                        }
                    }
                    x += slot->advance.x >> 6;
                }
            }

        private:

            FT_Face face_;
            uint32_t* pixels_;
            int width_;
            int height_;
            int stride_;
            int size_ = 16;
    };

    bool Exists(const std::string& path){
        struct stat info;
        return stat(path.c_str(), &info) == 0;
    }
}

namespace VGears{
    namespace AndroidApp{

        bool HasGameData(const std::string& directory){
            struct stat info;
            for (const char* name : {"/engine", "/game"}){
                if (stat((directory + name).c_str(), &info) != 0 || !S_ISDIR(info.st_mode)) return false;
            }
            return true;
        }

        void DrawMessage(ANativeWindow* window, const std::string& title, const std::string& text){
            if (window == nullptr) return;
            ANativeWindow_Buffer buffer;
            if (ANativeWindow_setBuffersGeometry(window, 0, 0, WINDOW_FORMAT_RGBA_8888) != 0) return;
            if (ANativeWindow_lock(window, &buffer, nullptr) != 0) return;
            uint32_t* pixels = static_cast<uint32_t*>(buffer.bits);
            for (int y = 0; y < buffer.height; ++ y){
                std::fill(pixels + y * buffer.stride, pixels + y * buffer.stride + buffer.width, 0xFF181010u);
            }
            FT_Library library;
            FT_Face face;
            if (FT_Init_FreeType(&library) == 0){
                bool found = false;
                for (const char* path : {
                  "/system/fonts/Roboto-Regular.ttf", "/system/fonts/NotoSans-Regular.ttf", "/system/fonts/DroidSans.ttf"
                }){
                    if (Exists(path) && FT_New_Face(library, path, 0, &face) == 0){found = true; break;}
                }
                if (found){
                    Painter painter(face, pixels, buffer.width, buffer.height, buffer.stride);
                    const int margin = buffer.width / 12;
                    const int max_width = buffer.width - 2 * margin;
                    const int body_size = std::max(16, std::min(buffer.width, buffer.height) / 18);
                    painter.SetSize(body_size * 3 / 2);
                    const std::vector<std::string> title_lines = painter.Wrap(title, max_width);
                    const int title_height = int(title_lines.size()) * painter.LineHeight();
                    const int title_line = painter.LineHeight();
                    painter.SetSize(body_size);
                    const std::vector<std::string> body_lines = painter.Wrap(text, max_width);
                    const int body_height = int(body_lines.size()) * painter.LineHeight();
                    int y = std::max(margin / 2, (buffer.height - title_height - body_height - body_size) / 2);
                    painter.SetSize(body_size * 3 / 2);
                    for (const std::string& line : title_lines){
                        y += title_line;
                        painter.Draw(line, margin, y - title_line / 4);
                    }
                    y += body_size;
                    painter.SetSize(body_size);
                    for (const std::string& line : body_lines){
                        y += painter.LineHeight();
                        painter.Draw(line, margin, y - painter.LineHeight() / 4);
                    }
                    FT_Done_Face(face);
                }
                FT_Done_FreeType(library);
            }
            ANativeWindow_unlockAndPost(window);
        }
    }
}

#endif
