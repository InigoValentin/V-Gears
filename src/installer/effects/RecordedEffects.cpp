/*
 * V-Gears
 * Copyright (C) 2022 V-Gears Team
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "installer/effects/RecordedEffects.h"
#include <algorithm>
#include <cctype>
#include <sstream>
#include <stdexcept>
#include <tuple>
#include "installer/effects/MeshFile.h"
#include "installer/effects/SpriteFile.h"

namespace{

    std::string Quote(const std::string& text){
        std::string result = "\"";
        for (char c : text){
            if (c == '"' || c == '\\') result += '\\';
            if (static_cast<unsigned char>(c) >= 0x20) result += c;
        }
        return result + "\"";
    }

    /**
     * Finds the file of a resource with an extension, like ".TIM".
     */
    const std::string& FileOf(const Recording::Resource& resource, const std::string& extension){
        for (const std::string& file : resource.files){
            if (file.size() < extension.size()) continue;
            if (std::equal(extension.begin(), extension.end(), file.end() - extension.size(), [](char a, char b){
              return a == std::toupper(static_cast<unsigned char>(b));
            })) return file;
        }
        throw std::runtime_error("A resource of the effect has no " + extension + " file.");
    }

    /**
     * The textures and the model of a model description file (.RSD): lines like PLY=1.PLY and TEX[0]=A.TIM.
     */
    struct Description{
        std::string model;
        std::vector<std::string> textures;
    };

    Description ReadDescription(const std::vector<uint8_t>& data){
        Description description;
        std::istringstream lines(std::string(data.begin(), data.end()));
        std::string line;
        while (std::getline(lines, line)){
            while (!line.empty() && std::isspace(static_cast<unsigned char>(line.back()))) line.pop_back();
            const size_t equal = line.find('=');
            if (equal == std::string::npos) continue;
            std::string key = line.substr(0, equal);
            std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c){return std::toupper(c);});
            if (key == "PLY") description.model = line.substr(equal + 1);
            else if (key.compare(0, 4, "TEX[") == 0) description.textures.push_back(line.substr(equal + 1));
        }
        if (description.model.empty()) throw std::runtime_error("A model description has no model.");
        return description;
    }

    /**
     * Writes where something is, as fields of a table.
     */
    void WritePlace(std::ostream& out, const Recording::Place& place){
        using Anchor = Recording::Place::Anchor;
        const auto source = [&](const Recording::Place::Source& from, const std::string& prefix){
            if (from.anchor == Anchor::POINT) out << ", " << prefix << "point = " << from.index;
            else if (from.anchor == Anchor::MODEL_POINT)
                out << ", " << prefix << "model_point = " << from.index + 1;
        };
        source(place.ground, "");
        // The height is written if it doesn't come from the same place.
        if (place.height.anchor != place.ground.anchor || place.height.index != place.ground.index
          || place.height_weight != 1){
            if (place.height.anchor == Anchor::TARGET) out << ", on_ground = true";
            else{
                source(place.height, "height_");
                if (place.height_weight != 1) out << ", height_weight = " << place.height_weight;
            }
        }
        const auto list = [&](const char* name, bool per_extent){
            bool used = false;
            for (const Recording::Value& v : place.offset) used = used || (per_extent ? v.per_extent : v.base) != 0;
            if (!used) return;
            out << ", " << name << " = {";
            for (unsigned int i = 0; i < 3; i ++)
                out << (i ? ", " : "") << (per_extent ? place.offset[i].per_extent : place.offset[i].base);
            out << "}";
        };
        list("offset", false);
        list("offset_extent", true);
    }

    /**
     * Writes how something is drawn, as fields of a table.
     */
    void WriteDrawing(std::ostream& out, const Recording::Drawing& drawing){
        out << "tick = " << drawing.tick;
        WritePlace(out, drawing.place);
        out << ", depth = " << drawing.depth.base;
        if (drawing.depth.per_extent != 0) out << ", depth_extent = " << drawing.depth.per_extent;
        const auto matrix = [&](const char* name, bool per_extent){
            out << ", " << name << " = {";
            for (unsigned int i = 0; i < 9; i ++)
                out << (i ? ", " : "") << (per_extent ? drawing.matrix[i].per_extent : drawing.matrix[i].base);
            out << "}";
        };
        matrix("matrix", false);
        bool grows = false;
        for (const Recording::Value& v : drawing.matrix) grows = grows || v.per_extent != 0;
        if (grows) matrix("matrix_extent", true);
        if (drawing.facing) out << ", facing = true";
    }

    /**
     * Brightness of a colour as the game draws it: half is full brightness.
     */
    double Brightness(uint32_t value){
        value &= 0xFF;
        return (value < 0x80 ? value * 2 : 255) / 255.0;
    }
}

void RecordedEffects::WriteHeader(std::ostream& out){
    out << "-- Battle effects recorded from ff7.exe by the installer. Generated file.\n"
        << "--\n"
        << "-- Times are in ticks, counted from 0. Every effect is recorded on one target. Positions and sizes are\n"
        << "-- in units of the original game (y goes down). A number with a field ending in _extent grows with the\n"
        << "-- size of the target: its value is field + field_extent * size.\n"
        << "--\n"
        << "-- sprites and models say what is drawn in every tick. Their place is the position of the target, or the\n"
        << "-- point of its model given by point (taken modulo the number of points) or by model_point (the position\n"
        << "-- in the list of points of the model), plus offset. The height can come from somewhere else: on_ground,\n"
        << "-- or height_point or height_model_point, with height_weight for a part of the height of that point.\n"
        << "-- depth moves them along the view (negative is toward the camera). matrix turns and scales them (3\n"
        << "-- by 3, by rows, 4096 is 1), relative to the camera if facing (x to the right, y down, z forward) and\n"
        << "-- to the scene if not.\n"
        << "-- A sprite is a frame of one of the animations, with a colour. A frame is a list of quads: x, y is\n"
        << "-- the corner and w, h the size, in units of 8 on the plane z = 0; u, v, w, h is the part of the image\n"
        << "-- (in pixels, in game/battle/images) it shows.\n"
        << "-- A model is one of meshes, a list of groups of triangles: vertices is a list of x, y, z, u, v, r, g, b\n"
        << "-- (u and v from 0 to 1) for every corner, and image is missing without texture. brightness goes from\n"
        << "-- 0 to 1 and u, v move the texture.\n"
        << "-- flashes are colours put over the screen. blend: 0 average, 1 add, 2 subtract, 3 add a quarter.\n"
        << "if Game == nil then Game = {} end\n"
        << "if Game.RecordedEffects == nil then Game.RecordedEffects = {magic = {}} end\n";
}

void RecordedEffects::WriteMagic(
  std::ostream& out, unsigned int effect, const Recording& recording, EffectAssets& assets
){
    // The images, animations and meshes used, without repetitions, in the order they are first used.
    struct Image{std::string name; unsigned int width, height;};
    std::vector<Image> images;
    std::map<std::tuple<unsigned int, std::string, unsigned int>, unsigned int> image_index;
    // An animation is drawn differently with other textures or palettes.
    // The last element is the quad of the squares, empty for the sprite files.
    using Key = std::tuple<unsigned int, unsigned int, std::vector<unsigned int>, int, std::vector<int>>;
    std::map<Key, std::pair<unsigned int, size_t>> animation_index;
    std::map<std::tuple<unsigned int, bool, unsigned int>, unsigned int> mesh_index;
    std::ostringstream animations, meshes, sprites, models;
    for (std::ostringstream* stream : {&animations, &meshes, &sprites, &models}) stream->precision(9);

    const auto resource = [&](unsigned int index) -> const Recording::Resource&{
        if (index >= recording.resources.size()) throw std::runtime_error("The effect uses an unknown resource.");
        return recording.resources[index];
    };
    // Saves a texture with a palette, and gets its number in the list of images.
    const auto use_image = [&](unsigned int holder, const std::string& name, unsigned int palette){
        const std::string& folder = resource(holder).folder;
        auto image = image_index.find({holder, name, palette});
        if (image == image_index.end()){
            const EffectAssets::Texture data = assets.ReadTexture(folder, name);
            // A texture without palettes has only the first one.
            if (palette >= std::max(data.palettes, 1u))
                throw std::runtime_error("The texture " + name + " doesn't have the palette used.");
            images.push_back({assets.SaveImage(folder, name, palette), data.width, data.height});
            image = image_index.emplace(
              std::make_tuple(holder, name, palette), static_cast<unsigned int>(images.size())
            ).first;
        }
        return image->second;
    };

    for (const Recording::Sprite& sprite : recording.sprites){
        std::vector<int> square;
        if (sprite.square){
            const SpriteFile::Quad& q = sprite.quad;
            square = {q.x, q.y, q.u, q.v, q.w, q.h, q.page, q.clut};
        }
        const Key key{sprite.square ? 0 : sprite.animation, sprite.texture, sprite.pages, sprite.palette, square};
        auto known = animation_index.find(key);
        if (known == animation_index.end()){
            // The frames of the sprite file, or the only one of a square.
            std::vector<SpriteFile::Frame> frames;
            std::vector<uint16_t> pages;
            if (sprite.square) frames = {{sprite.quad}};
            else{
                const Recording::Resource& source = resource(sprite.animation);
                const SpriteFile file(assets.ReadFile(source.folder, FileOf(source, ".SPT")));
                frames = file.GetFrames();
                pages = file.GetPages();
            }
            animations << "        {\n";
            for (const SpriteFile::Frame& frame : frames){
                animations << "            {";
                for (size_t q = 0; q < frame.size(); q ++){
                    const SpriteFile::Quad& quad = frame[q];
                    // A file with one texture page uses the texture of the effect. With more, each page has its own.
                    unsigned int texture = sprite.texture;
                    const size_t page = std::find(pages.begin(), pages.end(), quad.page) - pages.begin();
                    if (pages.size() > 1 && page < sprite.pages.size()) texture = sprite.pages[page];
                    const std::string& name = FileOf(resource(texture), ".TIM");
                    unsigned int palette = std::max(sprite.palette, 0);
                    if (sprite.palette < 0){
                        const EffectAssets::Texture data = assets.ReadTexture(resource(texture).folder, name);
                        palette = std::max(
                          static_cast<int>(quad.clut >> 6) - static_cast<int>(data.palette_row), 0
                        );
                    }
                    animations << (q ? ", " : "") << "{x = " << quad.x << ", y = " << quad.y << ", w = " << quad.w
                               << ", h = " << quad.h << ", u = " << quad.u << ", v = " << quad.v << ", image = "
                               << use_image(texture, name, palette) << ", flip_x = "
                               << ((quad.flags & 1) ? "true" : "false") << ", flip_y = "
                               << ((quad.flags & 2) ? "true" : "false") << ", blend = " << ((quad.page >> 5) & 3)
                               << "}";
                }
                animations << "},\n";
            }
            animations << "        },\n";
            known = animation_index.emplace(
              key, std::make_pair(static_cast<unsigned int>(animation_index.size()) + 1, frames.size())
            ).first;
        }
        // The game draws the last frame for the numbers past it.
        const size_t frame = std::min<size_t>(sprite.frame, known->second.second - 1);
        sprites << "        {";
        WriteDrawing(sprites, sprite);
        sprites << ", animation = " << known->second.first << ", frame = " << frame + 1;
        sprites << ", colour = {" << Brightness(sprite.colour) << ", " << Brightness(sprite.colour >> 8) << ", "
                << Brightness(sprite.colour >> 16) << "}},\n";
    }

    for (const Recording::Model& model : recording.models){
        // The second texture of a model is the one of the resource, if it has it.
        const bool second = (model.page & ~0x20) == 1;
        const unsigned int palette = std::max(model.palette, 0);
        const auto key = std::make_tuple(model.resource, second, palette);
        auto known = mesh_index.find(key);
        if (known == mesh_index.end()){
            const Recording::Resource& source = resource(model.resource);
            const Description description = ReadDescription(
              assets.ReadFile(source.folder, FileOf(source, ".RSD"))
            );
            const MeshFile mesh(assets.ReadFile(source.folder, description.model));
            meshes << "        {\n";
            for (const MeshFile::Group& group : mesh.GetGroups()){
                meshes << "            {";
                if (group.textured){
                    std::string name;
                    const bool has_second = std::any_of(source.files.begin(), source.files.end(), [](const std::string& f){
                        return f.size() > 4 && f.compare(f.size() - 4, 4, ".TIM") == 0;
                    });
                    if (second && has_second) name = FileOf(source, ".TIM");
                    else if (group.texture < description.textures.size()) name = description.textures[group.texture];
                    // Some models get their texture from the effect.
                    else name = FileOf(source, ".TIM");
                    meshes << "image = " << use_image(model.resource, name, palette) << ", ";
                }
                meshes << "vertices = {";
                for (const MeshFile::Vertex& v : group.vertices){
                    // The loader of the game makes the model bigger.
                    for (float p : v.position) meshes << p * source.scale << ",";
                    meshes << v.uv[0] << "," << v.uv[1] << "," << v.red / 255.0 << "," << v.green / 255.0 << ","
                           << v.blue / 255.0 << ",";
                }
                meshes << "}},\n";
            }
            meshes << "        },\n";
            known = mesh_index.emplace(key, static_cast<unsigned int>(mesh_index.size()) + 1).first;
        }
        models << "        {";
        WriteDrawing(models, model);
        models << ", mesh = " << known->second << ", brightness = " << model.brightness / 255.0 << ", blend = "
               << ((model.page >> 5) & 3) << ", u = " << (model.scroll & 0xFF) / 256.0 << ", v = "
               << (model.scroll >> 8) / 256.0 << "},\n";
    }

    // Each effect is made by its own function: Lua limits the constants of a function.
    out << "Game.RecordedEffects.magic[" << effect << "] = (function() return {\n    ticks = " << recording.ticks
        << ",\n    images = {\n";
    for (const Image& image : images){
        out << "        {name = " << Quote(image.name) << ", width = " << image.width << ", height = "
            << image.height << "},\n";
    }
    out << "    },\n    animations = {\n" << animations.str() << "    },\n    meshes = {\n" << meshes.str()
        << "    },\n    sprites = {\n" << sprites.str() << "    },\n    models = {\n" << models.str()
        << "    },\n    flashes = {\n";
    for (const Recording::Flash& f : recording.flashes){
        out << "        {tick = " << f.tick << ", colour = {" << f.red / 255.0 << ", " << f.green / 255.0 << ", "
            << f.blue / 255.0 << "}, blend = " << f.blend << "},\n";
    }
    out << "    },\n    hits = {";
    for (size_t i = 0; i < recording.hits.size(); i ++) out << (i ? ", " : "") << recording.hits[i];
    out << "},\n    sounds = {\n";
    for (const Recording::Sound& s : recording.sounds){
        out << "        {tick = " << s.tick << ", command = " << s.command << ", arguments = {" << s.first
            << ", " << s.second << "}},\n";
    }
    out << "    },\n} end)()\n";
}
