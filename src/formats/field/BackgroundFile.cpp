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

#include <cmath>
#include <OgreResourceGroupManager.h>
#include <OgreLogManager.h>
#include "formats/field/BackgroundFile.h"
#include "formats/field/BackgroundFileSerializer.h"

namespace VGears{

    /// Biggest group of hidden pixels of empty colors that is painted, instead of hidden, as a hole of the picture.
    static const size_t HOLE_MAX_PIXELS = 64;

    /// Groups of this size or less are holes wherever they are, the bigger ones only if they don't touch the border much.
    static const size_t HOLE_SMALL_PIXELS = 8;

    const String BackgroundFile::RESOURCE_TYPE("VGearsBackgroundFile");

    BackgroundFile::BackgroundFile(
      Ogre::ResourceManager *creator, const String &name,
      Ogre::ResourceHandle handle, const String &group, bool is_manual,
      Ogre::ManualResourceLoader *loader
   ) : Ogre::Resource(creator, name, handle, group, is_manual, loader)
    {createParamDictionary(RESOURCE_TYPE);}

    BackgroundFile::~BackgroundFile(){unload();}

    void BackgroundFile::loadImpl(){
        BackgroundFileSerializer serializer;
        Ogre::DataStreamPtr stream(
          Ogre::ResourceGroupManager::getSingleton().openResource(
            mName, mGroup, true, this
         )
       );
        serializer.ImportBackgroundFile(stream, this);
    }

    void BackgroundFile::unloadImpl(){
        for (auto& layer : layers_) memset(&layer, 0, sizeof(layer));
        for (auto& pal : palette_) memset(&pal, 0, sizeof(pal));
        for (size_t i(PAGE_COUNT); i --;){
            pages_[i].enabled = false;
            pages_[i].unknown_02 = 0;
            pages_[i].value_size = 0;
            pages_[i].data.clear();
        }
    }

    size_t BackgroundFile::CalculateSize() const{
        size_t data_size(0);
        for (size_t i(LAYER_COUNT); i-- ;)
            data_size += CalculateSize(layers_[i]);
        for (size_t i(PAGE_COUNT); i-- ;) data_size += CalculateSize(pages_[i]);
        return data_size;
    }

    size_t BackgroundFile::CalculateSize(const Layer &layer) const{
        return
          sizeof(layer.enabled)
          + sizeof(layer.width)
          + sizeof(layer.height)
          + sizeof(layer.unknown_06)
          + sizeof(layer.unknown_08)
          + sizeof(layer.unknown_0E)
          + (layer.sprites.size() * sizeof(layer.sprites[0]));
    }

    size_t BackgroundFile::CalculateSize(const Page &page) const{
        return
          sizeof(page.enabled)
          + sizeof(page.unknown_02)
          + sizeof(page.value_size)
          + page.data.size();
    }

    void BackgroundFile::AddAllSprites(SpritePtrList& sprites){
        for (size_t i(0); i < LAYER_COUNT; ++ i){
            if (layers_[i].enabled){
                for (auto& it : layers_[i].sprites){
                    SpriteData* ptr = &it;
                    sprites.push_back(ptr);
                }
                std::sort(layers_[i].sprites.begin(), layers_[i].sprites.end(), SpriteSorter);
            }
        }
    }

    Ogre::Image* BackgroundFile::CreateImage(const PaletteFilePtr &palette){
        assert(palette != nullptr);
        SpritePtrList sprites;
        palette_tiles_.clear();
        AddAllSprites(sprites);
        size_t width(1024);
        size_t row_pitch(width);
        size_t height(width);
        size_t pixel_count(width * height);
        Ogre::PixelFormat format(Ogre::PF_A8R8G8B8);
        size_t memory_size(
          Ogre::PixelUtil::getMemorySize(width, height, 1, format)
        );
        Ogre::MemoryDataStream *buffer(new Ogre::MemoryDataStream(memory_size));
        uint32 *color(reinterpret_cast<uint32*>(buffer->getPtr()));
        // The tiles don't fill the image: what they don't cover must be transparent, not whatever was in memory.
        memset(color, 0, memory_size);

        int dst_x(0), dst_y(0);
        int dst_x_16(0), dst_y_16(0);
        int dst_x_32(0), dst_y_32(0);
        int dst_n_16(0);

        for (auto it(sprites.begin()); it != sprites.end(); ++ it){
            SpriteData& sprite = **it;
            const SpriteList& base = layers_[0].sprites;
            const bool base_layer = !base.empty() && &sprite >= &base.front() && &sprite <= &base.back();
            const Page& data_page(pages_[sprite.data_page]);
            const Pixel& src(sprite.src);
            if (!data_page.enabled){
                Ogre::LogManager::getSingleton().stream()
                  << "Error: referencing an disabled data page";
            }
            // Position sprites in 32x32 blocks.
            if (sprite.width == 32){
                dst_x = dst_x_32;
                dst_y = dst_y_32;
                dst_x_32 += 32;
                if (dst_x_32 == width){
                    dst_y_32 += 32;
                    dst_x_32 = 0;
                }
            }
            else if (sprite.width == 16){
                // Start new 16x16*4 block
                if (dst_n_16 == 0){
                    dst_x_16 = dst_x_32;
                    dst_y_16 = dst_y_32;
                    dst_x_32 += 32;
                    if (dst_x_32 == width){
                        dst_y_32 += 32;
                        dst_x_32 = 0;
                    }
                }
                dst_x = dst_x_16;
                dst_y = dst_y_16;
                ++ dst_n_16;
                if (dst_n_16 == 1 || dst_n_16 == 3) dst_x_16 += 16;
                else if (dst_n_16 == 2){
                    dst_x_16 -= 16;
                    dst_y_16 += 16;
                }
                else if (dst_n_16 == 4) dst_n_16 = 0;
            }
            else{
                Ogre::LogManager::getSingleton().stream()
                  << "Error: sprite data with invalid size";
            }

            if (data_page.value_size == 2){
                for (uint16 y((*it)->height); y --;){
                    for (uint16 x((*it)->width); x--;){
                        size_t data_index(
                          (src.y + y) * PAGE_DATA_WIDTH + src.x + x
                        );
                        if (data_index >= data_page.colors.size()){
                            Ogre::LogManager::getSingleton().stream()
                              << "Error: data page Index out of Bounds "
                              << data_index;
                            continue;
                        }
                        Color colour(data_page.colors.at(data_index));
                        data_index = (dst_y + y) * row_pitch + dst_x + x;
                        if (data_index >= pixel_count){
                            Ogre::LogManager::getSingleton().stream()
                              << "Error: writing Pixel out of Bounds "
                              << data_index << " " << (dst_x + x) << " x "
                              << dst_y + y;
                        }
                        color[data_index] = colour.getAsARGB();
                    }
                }
            }
            else if (data_page.value_size == 1){
                if (sprite.palette_page >= palette->GetPages().size()){
                    // fr_e substrative blending hack.
                    if (
                      mName.compare("fr_e.background") == 0
                      && sprite.has_blending
                      && palette->GetPages().size() == 2
                    ){
                        // Repair palette id.
                        sprite.palette_page = sprite.data_page > 16;
                        sprite.blending = 2; // Substrative blending.
                    }
                    // lastmap hack
                    else if (
                      mName.compare("lastmap.background") == 0
                      && sprite.has_blending
                      && palette->GetPages().size() >= 7
                    ){
                        sprite.palette_page = 6; // Repair palette id
                        sprite.blending = 2; // Substrative blending
                    }
                    else{
                        Ogre::LogManager::getSingleton().stream()
                          << "Error: palette page Index out of Bounds "
                          << sprite.palette_page;
                    }
                }
                const PaletteFile::Page& palette_page(
                  palette->GetPage(sprite.palette_page)
                );
                bool first_color_hidden(false);
                if (sprite.palette_page < PALETTE_ENTRY_COUNT){
                    first_color_hidden = palette_[sprite.palette_page] > 0;
                }
                // Remember the tile, for the palette animations.
                PaletteTile palette_tile;
                palette_tile.x = dst_x;
                palette_tile.y = dst_y;
                palette_tile.width = sprite.width;
                palette_tile.height = sprite.height;
                palette_tile.palette_page = sprite.palette_page;
                palette_tile.first_color_hidden = first_color_hidden;
                palette_tile.indexes.assign(
                  static_cast<size_t>(sprite.width) * sprite.height, 0
                );
                // The pixels that took an empty entry and were hidden, with the color they would have.
                std::vector<uint32> hidden_empty(static_cast<size_t>(sprite.width) * sprite.height, 0);
                for (uint16 y(sprite.height); y --;){
                    for (uint16 x(sprite.width); x --;){
                        size_t data_index(
                          (src.y + y) * PAGE_DATA_WIDTH + src.x + x
                        );
                        if (data_index >= data_page.data.size()){
                            Ogre::LogManager::getSingleton().stream()
                              << "Error: data page Index out of Bounds "
                              << data_index;
                            continue;
                        }
                        uint8 index(data_page.data.at(data_index));
                        palette_tile.indexes[
                          static_cast<size_t>(y) * sprite.width + x
                        ] = index;
                        if (index >= palette_page.size()){
                            Ogre::LogManager::getSingleton().stream()
                              << "Error: palette page Index out of Bounds "
                              << index;
                        }
                        data_index = (dst_y + y) * row_pitch + dst_x + x;
                        if (data_index >= pixel_count){
                            Ogre::LogManager::getSingleton().stream()
                              << "Error: writing Pixel out of Bounds "
                              << data_index << " " << (dst_x + x) << " x "
                              << dst_y + y;
                        }
                        Color colour(palette_page[index]);
                        // Strange PC version behavior: empty colors are
                        // replaced by the first color and the first color is
                        // hidden by a flag.
                        const bool empty_color = (colour == Color::ZERO);
                        if (empty_color) colour = palette_page[0];
                        // A page whose first color is a bright marker (the yellow of mds6_2, the green
                        // of mds5_1) uses it as the key of the hidden color: the empty entries that
                        // took it are hidden too, or they would be painted with that color. When
                        // the first color is a dark one, the empty entries are painted with it,
                        // as the dithering of the ground of mds6_2 needs.
                        const float marker_level = 24.0f / 31.0f;
                        const bool bright_first_color = (
                          palette_page[0].r >= marker_level || palette_page[0].g >= marker_level
                          || palette_page[0].b >= marker_level
                        );
                        // A first color that has every channel at 8 or more, like the blue of a sky, is part of the
                        // picture, not a marker: the empty entries that took it are painted with it, as opaque pixels.
                        const float picture_level = 8.0f / 31.0f;
                        const bool picture_first_color = (
                          palette_page[0].r >= picture_level && palette_page[0].g >= picture_level
                          && palette_page[0].b >= picture_level
                        );
                        // Only in the first layer, which has nothing behind it: in the layers in front, the hidden
                        // pixels let the layers behind show.
                        const bool painted_empty = (
                          base_layer && empty_color && first_color_hidden && picture_first_color
                        );
                        if (
                          (index == 0 && first_color_hidden)
                          || (empty_color && first_color_hidden && bright_first_color && !painted_empty)
                        ){
                            if (index != 0){
                                Color shown(palette_page[0]);
                                shown.a = (shown.r != 0 || shown.g != 0 || shown.b != 0) ? 0.5 : 1;
                                hidden_empty[static_cast<size_t>(y) * sprite.width + x] = shown.getAsARGB();
                            }
                            colour.a = 0;
                        }
                        else if (
                          colour.a
                          && (colour.r != 0 || colour.g != 0 || colour.b != 0)
                        ){
                            colour.a = 0.5;
                        }
                        else colour.a = 1;
                        if (painted_empty) colour.a = 1;
                        // Some palettes of the PC data fill with this green or with pure yellow what
                        // the first layer leaves empty, for the layers in front to cover. It is not
                        // part of the picture: behind the glass of the counter of jun_w, or in the
                        // gaps of the walls of mkt_w, there is nothing.
                        if (
                          base_layer && std::lround(colour.b * 31.0f) == 0
                          && std::lround(colour.g * 31.0f) == 31
                          && (std::lround(colour.r * 31.0f) == 6 || std::lround(colour.r * 31.0f) == 31)
                        ) colour.a = 0;
                        color[data_index] = colour.getAsARGB();
                    }
                }
                // A small group of hidden pixels that is almost all inside the sprite, all of them of empty colors, is a hole of the
                // picture, like the dots in the glow of the lamps or the dithered lights, not a part that is empty: it is
                // painted. The groups that have many pixels on the border of the sprite or touch any other hidden pixel are left as they are.
                const size_t sprite_size(static_cast<size_t>(sprite.width) * sprite.height);
                std::vector<bool> grouped(sprite_size, false);
                for (size_t start(0); start < sprite_size; ++ start){
                    const bool hidden_start((color[(dst_y + start / sprite.width) * row_pitch + dst_x + start % sprite.width] >> 24) == 0);
                    if (!hidden_start || grouped[start]) continue;
                    std::vector<size_t> group{start};
                    grouped[start] = true;
                    bool hole(true);
                    size_t on_border(0);
                    for (size_t next(0); next < group.size(); ++ next){
                        const int gx(static_cast<int>(group[next] % sprite.width));
                        const int gy(static_cast<int>(group[next] / sprite.width));
                        if (hidden_empty[group[next]] == 0) hole = false;
                        if (gx == 0 || gy == 0 || gx == sprite.width - 1 || gy == sprite.height - 1) ++ on_border;
                        for (int dy(-1); dy <= 1; ++ dy){
                            for (int dx(-1); dx <= 1; ++ dx){
                                const int nx(gx + dx);
                                const int ny(gy + dy);
                                if (nx < 0 || ny < 0 || nx >= sprite.width || ny >= sprite.height) continue;
                                const size_t other(static_cast<size_t>(ny) * sprite.width + nx);
                                if (grouped[other] || (color[(dst_y + ny) * row_pitch + dst_x + nx] >> 24) != 0) continue;
                                grouped[other] = true;
                                group.push_back(other);
                            }
                        }
                    }
                    if (!hole || group.size() > HOLE_MAX_PIXELS) continue;
                    if (group.size() > HOLE_SMALL_PIXELS && on_border * 8 > group.size()) continue;
                    for (const size_t pixel : group)
                        color[(dst_y + pixel / sprite.width) * row_pitch + dst_x + pixel % sprite.width] = hidden_empty[pixel];
                }
                if (sprite.palette_page < palette->GetPages().size()){
                    palette_tiles_.push_back(std::move(palette_tile));
                }
            }
            // Source in the texture atlas is where it's just copied to.
            sprite.src.x = dst_x;
            sprite.src.y = dst_y;
        }
        Ogre::DataStreamPtr stream(buffer);
        Ogre::Image *image(new Ogre::Image());
        image->loadRawData(stream, width, height, format);
        return image;
    }

    bool BackgroundFile::SpriteSorter(SpriteData sprite1, SpriteData sprite2){
        if (sprite1.dst.y == sprite2.dst.y) return sprite1.dst.x < sprite2.dst.x;
        else return sprite1.dst.y < sprite2.dst.y;
    }

}
