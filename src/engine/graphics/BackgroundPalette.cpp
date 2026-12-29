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


#include <algorithm>
#include <OgreResourceGroupManager.h>
#include "engine/graphics/BackgroundPalette.h"
#include "common/Logger.h"

namespace{
    /**
     * Reads little endian values from a buffer.
     */
    class Reader{
        public:
            Reader(const char* data, size_t size): data_(data), size_(size), pos_(0), ok_(true){}
            uint16_t U16(){
                if (pos_ + 2 > size_){ok_ = false; return 0;}
                const uint16_t v = static_cast<uint8_t>(data_[pos_])
                  | (static_cast<uint8_t>(data_[pos_ + 1]) << 8);
                pos_ += 2;
                return v;
            }
            uint8_t U8(){
                if (pos_ + 1 > size_){ok_ = false; return 0;}
                return static_cast<uint8_t>(data_[pos_ ++]);
            }
            bool Read(void* dest, size_t size){
                if (pos_ + size > size_){ok_ = false; return false;}
                std::copy(data_ + pos_, data_ + pos_ + size, static_cast<char*>(dest));
                pos_ += size;
                return true;
            }
            bool Ok() const{return ok_;}
            size_t Remaining() const{return size_ - pos_;}
        private:
            const char* data_;
            size_t size_;
            size_t pos_;
            bool ok_;
    };

    /**
     * Value of a byte parameter as signed.
     */
    int SignedByte(int value){
        value &= 0xFF;
        return (value & 0x80) ? value - 256 : value;
    }
}

bool BackgroundPalette::Load(const Ogre::String& name){
    Clear();
    Ogre::DataStreamPtr stream;
    try{
        stream = Ogre::ResourceGroupManager::getSingleton().openResource(name);
    }
    catch (const Ogre::Exception&){
        LOG_ERROR("Background palette: can't open '" + name + "'.");
        return false;
    }
    std::vector<char> data(stream->size());
    if (!data.empty()) stream->read(data.data(), data.size());
    Reader reader(data.data(), data.size());
    char magic[4] = {0, 0, 0, 0};
    reader.Read(magic, 4);
    if (!reader.Ok() || std::string(magic, 4) != "VGPL"){
        LOG_ERROR("Background palette: '" + name + "' is not a palette file.");
        return false;
    }
    const int page_count = reader.U16();
    const int colors = reader.U16();
    // The counts come from the file: the colors of the pages have to be in the data (2 bytes each), or it would
    // reserve gigabytes for a damaged file.
    if (static_cast<size_t>(page_count) * colors * 2 > reader.Remaining()){
        LOG_ERROR("Background palette: '" + name + "' is truncated.");
        Clear();
        return false;
    }
    pages_.assign(page_count, std::vector<uint16_t>(colors, 0));
    for (auto& page : pages_){
        for (auto& color : page) color = reader.U16();
    }
    bright_first_.clear();
    for (const auto& page : pages_) bright_first_.push_back(!page.empty() && IsBrightFirstColor(page[0]));
    const uint32_t tile_count = reader.U16() | (static_cast<uint32_t>(reader.U16()) << 16);
    for (uint32_t i = 0; i < tile_count && reader.Ok(); ++ i){
        Tile tile;
        tile.x = reader.U16();
        tile.y = reader.U16();
        tile.width = reader.U16();
        tile.height = reader.U16();
        tile.page = reader.U16();
        tile.first_hidden = reader.U8() != 0;
        // The same for the indexes of the tile (a byte each).
        if (static_cast<size_t>(tile.width) * tile.height > reader.Remaining()){
            LOG_ERROR("Background palette: '" + name + "' is truncated.");
            Clear();
            return false;
        }
        tile.indexes.resize(static_cast<size_t>(tile.width) * tile.height);
        reader.Read(tile.indexes.data(), tile.indexes.size());
        tiles_.push_back(std::move(tile));
    }
    if (!reader.Ok()){
        LOG_ERROR("Background palette: '" + name + "' is truncated.");
        Clear();
        return false;
    }
    dirty_.assign(pages_.size(), false);
    return true;
}

void BackgroundPalette::Clear(){
    pages_.clear();
    tiles_.clear();
    dirty_.clear();
    bright_first_.clear();
    std::fill(array_.begin(), array_.end(), 0);
}

bool BackgroundPalette::IsEmpty() const{return tiles_.empty();}

void BackgroundPalette::Store(int page, int slot, int count){
    if (page < 0 || page >= static_cast<int>(pages_.size())) return;
    const int first = slot * SLOT_COLORS;
    for (int i = 0; i < count; ++ i){
        if (first + i < 0 || first + i >= ARRAY_SIZE) break;
        if (i >= static_cast<int>(pages_[page].size())) break;
        array_[first + i] = pages_[page][i];
    }
}

void BackgroundPalette::Load(int slot, int page, int count){
    if (page < 0 || page >= static_cast<int>(pages_.size())) return;
    const int first = slot * SLOT_COLORS;
    for (int i = 0; i < count; ++ i){
        if (first + i < 0 || first + i >= ARRAY_SIZE) break;
        if (i >= static_cast<int>(pages_[page].size())) break;
        pages_[page][i] = array_[first + i];
    }
    dirty_[page] = true;
}

void BackgroundPalette::Copy(int source, int destination, int count){
    const int from = source * SLOT_COLORS;
    const int to = destination * SLOT_COLORS;
    for (int i = 0; i < count; ++ i){
        if (from + i < 0 || from + i >= ARRAY_SIZE || to + i < 0 || to + i >= ARRAY_SIZE) break;
        array_[to + i] = array_[from + i];
    }
}

uint16_t BackgroundPalette::MultiplyColor(uint16_t color, int red, int green, int blue){
    // The original game doubles the 5 bit channels and multiplies, so the multiplier 64 keeps the
    // channel. The green and blue channels take one bit of the channel under them, as it does.
    int r = (((color << 1) & 0x3F) * (red & 0xFF)) >> 7;
    int g = (((color >> 4) & 0x3F) * (green & 0xFF)) >> 7;
    int b = (((color >> 9) & 0x3F) * (blue & 0xFF)) >> 7;
    r = std::min(r, 31);
    g = std::min(g, 31);
    b = std::min(b, 31);
    uint16_t result = static_cast<uint16_t>((b << 10) | (g << 5) | r | (color & 0x8000));
    // Black stays opaque black, not an empty color.
    if (result == 0) result = 0x8000;
    return result;
}

uint16_t BackgroundPalette::AddToColor(uint16_t color, int red, int green, int blue){
    const int r = std::max(0, std::min(31, (color & 0x1F) + red));
    const int g = std::max(0, std::min(31, ((color >> 5) & 0x1F) + green));
    const int b = std::max(0, std::min(31, ((color >> 10) & 0x1F) + blue));
    uint16_t result = static_cast<uint16_t>((b << 10) | (g << 5) | r | (color & 0x8000));
    if (result == 0 && color != 0) result = 0x8000;
    return result;
}

void BackgroundPalette::Multiply(
  int source, int destination, int start, int count, int red, int green, int blue
){
    const int from = source * SLOT_COLORS;
    const int to = destination * SLOT_COLORS;
    for (int i = start; i < start + count; ++ i){
        if (from + i < 0 || from + i >= ARRAY_SIZE || to + i < 0 || to + i >= ARRAY_SIZE) break;
        const uint16_t color = array_[from + i];
        // Empty colors are not changed.
        if (color == 0) continue;
        array_[to + i] = MultiplyColor(color, red, green, blue);
    }
}

void BackgroundPalette::Add(int source, int destination, int red, int green, int blue, int count){
    const int from = source * SLOT_COLORS;
    const int to = destination * SLOT_COLORS;
    red = SignedByte(red);
    green = SignedByte(green);
    blue = SignedByte(blue);
    for (int i = 0; i < count; ++ i){
        if (from + i < 0 || from + i >= ARRAY_SIZE || to + i < 0 || to + i >= ARRAY_SIZE) break;
        array_[to + i] = AddToColor(array_[from + i], red, green, blue);
    }
}

void BackgroundPalette::AddColors(
  int source, int destination, int start, int count, int red, int green, int blue
){
    const int from = source * SLOT_COLORS;
    const int to = destination * SLOT_COLORS;
    red = SignedByte(red);
    green = SignedByte(green);
    blue = SignedByte(blue);
    for (int i = start; i < start + count; ++ i){
        if (from + i < 0 || from + i >= ARRAY_SIZE || to + i < 0 || to + i >= ARRAY_SIZE) break;
        array_[to + i] = AddToColor(array_[from + i], red, green, blue);
    }
}

void BackgroundPalette::CopyColors(
  int source, int source_start, int destination, int destination_start, int count
){
    const int from = source * SLOT_COLORS + source_start;
    const int to = destination * SLOT_COLORS + destination_start;
    for (int i = 0; i < count; ++ i){
        if (from + i < 0 || from + i >= ARRAY_SIZE || to + i < 0 || to + i >= ARRAY_SIZE) break;
        array_[to + i] = array_[from + i];
    }
}

void BackgroundPalette::Rotate(int source, int destination, int shift, int count){
    const int from = source * SLOT_COLORS;
    const int to = destination * SLOT_COLORS;
    const auto copy = [this, from, to](int source_color, int destination_color){
        const int a = from + source_color;
        const int b = to + destination_color;
        if (a >= 0 && a < ARRAY_SIZE && b >= 0 && b < ARRAY_SIZE) array_[b] = array_[a];
    };
    // The two loops of ff7.exe (0x61ae43), which take one color more than the count.
    for (int i = 0; shift + i <= count; ++ i) copy(i, shift + i);
    for (int i = 0; count - shift + i <= count; ++ i) copy(count - shift + i, i);
}

/// Biggest group of hidden pixels of empty colors that is painted, instead of hidden, as a hole (as in the installer).
static const size_t HOLE_MAX_PIXELS = 64;

/// Groups of this size or less are holes wherever they are, the bigger ones only if they don't touch the border much.
static const size_t HOLE_SMALL_PIXELS = 8;

bool BackgroundPalette::IsBrightFirstColor(uint16_t first){
    // A channel of 24 or more out of 31 (see the installer).
    return (first & 0x1F) >= 24 || ((first >> 5) & 0x1F) >= 24 || ((first >> 10) & 0x1F) >= 24;
}

void BackgroundPalette::ToRgba(
  uint16_t color, uint16_t first, int index, bool first_hidden, uint8_t* rgba, int bright_first
){
    // Strange PC version behavior, as in the installer: empty colors are replaced by the first
    // color, and the first color is hidden by a flag.
    const bool empty = (color == 0);
    if (color == 0) color = first;
    const int r = color & 0x1F;
    const int g = (color >> 5) & 0x1F;
    const int b = (color >> 10) & 0x1F;
    rgba[0] = static_cast<uint8_t>(r / 31.0f * 255.0f);
    rgba[1] = static_cast<uint8_t>(g / 31.0f * 255.0f);
    rgba[2] = static_cast<uint8_t>(b / 31.0f * 255.0f);
    // The empty entries that took a visible first color are hidden too (see the installer).
    if (index == 0 && first_hidden) rgba[3] = 0;
    else if (empty && first_hidden && (bright_first < 0 ? IsBrightFirstColor(first) : bright_first != 0)) rgba[3] = 0;
    else if ((color & 0x8000) && (r != 0 || g != 0 || b != 0)) rgba[3] = 127;
    else rgba[3] = 255;
}

bool BackgroundPalette::Paint(Ogre::Image& image){
    if (std::none_of(dirty_.begin(), dirty_.end(), [](bool d){return d;})) return false;
    uint8_t* data = image.getData();
    const size_t width = image.getWidth();
    const size_t height = image.getHeight();
    if (data == nullptr || image.getFormat() != Ogre::PF_BYTE_RGBA) return false;
    for (const Tile& tile : tiles_){
        if (tile.page >= pages_.size() || !dirty_[tile.page]) continue;
        if (static_cast<size_t>(tile.x) + tile.width > width) continue;
        if (static_cast<size_t>(tile.y) + tile.height > height) continue;
        const std::vector<uint16_t>& colors = pages_[tile.page];
        const uint16_t first = colors.empty() ? 0 : colors[0];
        const int bright = tile.page < bright_first_.size() && bright_first_[tile.page] ? 1 : 0;
        for (int y = 0; y < tile.height; ++ y){
            for (int x = 0; x < tile.width; ++ x){
                const int index = tile.indexes[static_cast<size_t>(y) * tile.width + x];
                const uint16_t color = index < static_cast<int>(colors.size()) ? colors[index] : 0;
                uint8_t* pixel = data + ((tile.y + y) * width + tile.x + x) * 4;
                ToRgba(color, first, index, tile.first_hidden, pixel, bright);
            }
        }
        // A small group of hidden pixels that is almost all inside the tile, all of them of empty colors, is a hole of the picture, not a
        // part that is empty, like the installer decides: it is painted with the first color.
        if (!tile.first_hidden || bright == 0) continue;
        const size_t size = static_cast<size_t>(tile.width) * tile.height;
        const auto hidden = [&](size_t i){
            return data[((tile.y + i / tile.width) * width + tile.x + i % tile.width) * 4 + 3] == 0;
        };
        const auto empty = [&](size_t i){
            const int index = tile.indexes[i];
            return index != 0 && (index >= static_cast<int>(colors.size()) || colors[index] == 0);
        };
        std::vector<bool> grouped(size, false);
        for (size_t start = 0; start < size; ++ start){
            if (grouped[start] || !hidden(start)) continue;
            std::vector<size_t> group{start};
            grouped[start] = true;
            bool hole = true;
            size_t on_border = 0;
            for (size_t next = 0; next < group.size(); ++ next){
                const int gx = static_cast<int>(group[next] % tile.width);
                const int gy = static_cast<int>(group[next] / tile.width);
                if (!empty(group[next])) hole = false;
                if (gx == 0 || gy == 0 || gx == tile.width - 1 || gy == tile.height - 1) ++ on_border;
                for (int dy = -1; dy <= 1; ++ dy){
                    for (int dx = -1; dx <= 1; ++ dx){
                        const int nx = gx + dx, ny = gy + dy;
                        if (nx < 0 || ny < 0 || nx >= tile.width || ny >= tile.height) continue;
                        const size_t other = static_cast<size_t>(ny) * tile.width + nx;
                        if (grouped[other] || !hidden(other)) continue;
                        grouped[other] = true;
                        group.push_back(other);
                    }
                }
            }
            if (!hole || group.size() > HOLE_MAX_PIXELS) continue;
            if (group.size() > HOLE_SMALL_PIXELS && on_border * 8 > group.size()) continue;
            for (const size_t pixel : group)
                ToRgba(first, first, 1, false, data + ((tile.y + pixel / tile.width) * width + tile.x + pixel % tile.width) * 4, 0);
        }
    }
    std::fill(dirty_.begin(), dirty_.end(), false);
    return true;
}
