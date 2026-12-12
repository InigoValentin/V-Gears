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
#include <array>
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
        std::string files;
        for (const std::string& file : resource.files) files += (files.empty() ? "" : ", ") + file;
        throw std::runtime_error("A resource of the effect has no " + extension + " file (it has: " + files + ").");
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
            else if (from.anchor == Anchor::SCENE) out << ", " << prefix << "scene = true";
            else if (from.anchor == Anchor::CREATURE_BONE) out << ", " << prefix << "bone = " << from.index;
            else if (from.anchor == Anchor::VIEW) out << ", " << prefix << "view = true";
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
        if (drawing.side.base != 0) out << ", side = " << drawing.side.base;
        if (drawing.side.per_extent != 0) out << ", side_extent = " << drawing.side.per_extent;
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

    /** Entries of a list that go in the same function of a file. */
    constexpr size_t PART_SIZE = 1000;

    /**
     * A list of a file, with an entry in every line. Lua limits how many different numbers a function can have, so
     * the long ones are made by several functions, written before the table of the effect.
     */
    class List{

        public:

            List(const std::string& name, const std::string& entries): name_(name), entries_(entries){}

            /** Writes the functions of a long list. */
            void WriteParts(std::ostream& out) const{
                if (!IsLong()) return;
                out << "local " << name_ << " = {}\n";
                std::istringstream lines(entries_);
                std::string line;
                size_t count = 0;
                while (std::getline(lines, line)){
                    if (count % PART_SIZE == 0) out << "add(" << name_ << ", (function() return {\n";
                    out << line << "\n";
                    count ++;
                    if (count % PART_SIZE == 0) out << "} end)())\n";
                }
                if (count % PART_SIZE != 0) out << "} end)())\n";
            }

            /** Writes the field of the table of the effect. */
            void WriteField(std::ostream& out) const{
                if (IsLong()) out << "    " << name_ << " = " << name_ << ",\n";
                else out << "    " << name_ << " = {\n" << entries_ << "    },\n";
            }

            bool IsLong() const{
                return static_cast<size_t>(std::count(entries_.begin(), entries_.end(), '\n')) > PART_SIZE;
            }

        private:

            std::string name_;
            std::string entries_;
    };

    /**
     * Brightness of a colour as the game draws it: half is full brightness.
     */
    double Brightness(uint32_t value){
        value &= 0xFF;
        return (value < 0x80 ? value * 2 : 255) / 255.0;
    }
}

void RecordedEffects::WriteHeader(std::ostream& out){
    out << "-- A battle effect recorded from ff7.exe by the installer. Generated file.\n"
        << "--\n"
        << "-- Times are in ticks, counted from 0. Every effect is recorded on one target. Positions and sizes are\n"
        << "-- in units of the original game (y goes down). A number with a field ending in _extent grows with the\n"
        << "-- size of the target: its value is field + field_extent * size.\n"
        << "--\n"
        << "-- sprites and models say what is drawn in every tick. Their place is the position of the target, or the\n"
        << "-- point of its model given by point (taken modulo the number of points) or by model_point (the position\n"
        << "-- in the list of points of the model), plus offset. The height can come from somewhere else: on_ground,\n"
        << "-- or height_point or height_model_point, with height_weight for a part of the height of that point.\n"
        << "-- In the effects of the summons the places can also be in the scene (scene: the targets are at its\n"
        << "-- origin and z goes toward them) or from a bone of the creature (bone).\n"
        << "-- Some are placed from the camera (view): offset is to the right, down and forward from it.\n"
        << "-- side moves them to the right of the view (impacts and others).\n"
        << "-- depth moves them along the view (negative is toward the camera). matrix turns and scales them (3\n"
        << "-- by 3, by rows, 4096 is 1), relative to the camera if facing (x to the right, y down, z forward) and\n"
        << "-- to the scene if not.\n"
        << "-- A sprite is a frame of one of the animations, with a colour. A frame is a list of quads: x, y is\n"
        << "-- the corner and w, h the size, in units of 8 on the plane z = 0; u, v, w, h is the part of the image\n"
        << "-- (in pixels, in game/battle/images) it shows.\n"
        << "-- A model is one of meshes, a list of groups of triangles: vertices is a list of x, y, z, u, v, r, g, b\n"
        << "-- (u and v from 0 to 1) for every corner, and image is missing without texture. brightness goes from\n"
        << "-- 0 to 1 and u, v move the texture.\n"
        << "-- polygons are dots (one corner), lines (two), triangles and squares (the triangles 0, 1, 2 and 1, 3, 2): corners\n"
        << "-- are x, y, z from their place, colours r, g, b of every corner, uv the place of every corner in the\n"
        << "-- image (from 0 to 1), and blend -1 is opaque. The corners of the facing ones are relative to the\n"
        << "-- camera, from their place moved depth along the view.\n"
        << "-- creature (summons) says where the creature is in the ticks it's shown, with yaw its turn from\n"
        << "-- facing the targets (4096 is a whole turn), and camera where the camera is and the point it looks\n"
        << "-- at; the heights of the ones that follow the creature are from the root of its model.\n"
        << "-- sounds are the ones that start in a tick, by the name of the installed sounds.\n"
        << "-- distance (enemy skills) is there if the effect goes from the caster to the target: its places are\n"
        << "-- in the scene, with the target at the origin and the caster that far along z. caster_point (or\n"
        << "-- caster_model_point) is the point of the model of the caster where what is there comes from.\n"
        << "-- knights says when each of the knights of Knights of the Round appears.\n"
        << "-- flashes are colours put over the screen. blend: 0 average, 1 add, 2 subtract, 3 add a quarter.\n"
        << "-- projection says when the effect changes the projection distance of the battle (512 when it\n"
        << "-- starts, for a screen 240 high): the camera zooms with it.\n";
}

void RecordedEffects::WriteEffect(std::ostream& out, const Recording& recording, EffectAssets& assets){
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
    // The data of a texture, asked for once: it is used for every sprite and polygon.
    std::map<std::pair<unsigned int, std::string>, EffectAssets::Texture> textures;
    const auto read_texture = [&](unsigned int holder, const std::string& name){
        auto known = textures.find({holder, name});
        if (known == textures.end()){
            known = textures.emplace(
              std::make_pair(holder, name), assets.ReadTexture(resource(holder).folder, name)
            ).first;
        }
        return known->second;
    };
    // Saves a texture with a palette, and gets its number in the list of images.
    const auto use_image = [&](unsigned int holder, const std::string& name, unsigned int palette){
        const std::string& folder = resource(holder).folder;
        auto image = image_index.find({holder, name, palette});
        if (image == image_index.end()){
            const EffectAssets::Texture data = read_texture(holder, name);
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
                    // A file of sprites loaded alone shares the texture of the one before it.
                    const auto has_texture = [&](unsigned int index){
                        const Recording::Resource& r = resource(index);
                        return std::any_of(r.files.begin(), r.files.end(), [](const std::string& f){
                            return f.size() > 4 && std::equal(f.end() - 4, f.end(), ".TIM", [](char c, char d){
                                return std::toupper(static_cast<unsigned char>(c)) == d;
                            });
                        });
                    };
                    while (texture > 0 && !has_texture(texture) && pages.size() <= 1) texture --;
                    const size_t page = std::find(pages.begin(), pages.end(), quad.page) - pages.begin();
                    if (pages.size() > 1 && page < sprite.pages.size()) texture = sprite.pages[page];
                    const std::string& name = FileOf(resource(texture), ".TIM");
                    unsigned int palette = std::max(sprite.palette, 0);
                    const EffectAssets::Texture data = read_texture(texture, name);
                    if (sprite.palette < 0){
                        palette = std::max(
                          static_cast<int>(quad.clut >> 6) - static_cast<int>(data.palette_row), 0
                        );
                    }
                    // Some textures have one palette and the sprites ask for others, as some polygons do: they get
                    // the first one (assumed).
                    if (palette >= std::max(data.palettes, 1u)) palette = 0;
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
                        return f.size() > 4 && std::equal(f.end() - 4, f.end(), ".TIM", [](char c, char d){
                                return std::toupper(static_cast<unsigned char>(c)) == d;
                            });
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

    std::ostringstream polygons;
    polygons.precision(9);
    for (const Recording::Polygon& polygon : recording.polygons){
        polygons << "        {tick = " << polygon.tick;
        WritePlace(polygons, polygon.place);
        if (polygon.facing){
            polygons << ", facing = true, depth = " << polygon.depth.base;
            if (polygon.depth.per_extent != 0) polygons << ", depth_extent = " << polygon.depth.per_extent;
        }
        const auto corners = [&](const char* name, bool per_extent){
            polygons << ", " << name << " = {";
            for (unsigned int v = 0; v < polygon.corners; v ++){
                for (unsigned int i = 0; i < 3; i ++){
                    const Recording::Value& value = polygon.offsets[v][i];
                    polygons << (v || i ? "," : "") << (per_extent ? value.per_extent : value.base);
                }
            }
            polygons << "}";
        };
        corners("corners", false);
        bool grows = false;
        for (const auto& corner : polygon.offsets)
            for (const Recording::Value& v : corner) grows = grows || v.per_extent != 0;
        if (grows) corners("corners_extent", true);
        // With a texture, half is full brightness, as in the sprites.
        const bool textured = polygon.texture >= 0;
        if (textured){
            const std::string& name = FileOf(resource(polygon.texture), ".TIM");
            const EffectAssets::Texture data = read_texture(polygon.texture, name);
            const int row = static_cast<int>(polygon.clut >> 6) - static_cast<int>(data.palette_row);
            // Some textures have one palette and the polygons ask for others: they get the first one (assumed).
            const bool known = row >= 0 && row < static_cast<int>(data.palettes);
            const unsigned int image = use_image(polygon.texture, name, known ? row : 0);
            polygons << ", image = " << image << ", uv = {";
            for (unsigned int v = 0; v < polygon.corners; v ++)
                polygons << (v ? "," : "") << static_cast<double>(polygon.uv[v][0]) / data.width << ","
                         << static_cast<double>(polygon.uv[v][1]) / data.height;
            polygons << "}";
        }
        polygons << ", colours = {";
        for (unsigned int v = 0; v < polygon.corners; v ++)
            for (unsigned int i = 0; i < 3; i ++)
                polygons << (v || i ? "," : "")
                         << (textured ? Brightness(polygon.colours[v][i]) : polygon.colours[v][i] / 255.0);
        polygons << "}, blend = " << polygon.blend << "},\n";
    }

    const std::array<List, 3> lists = {
      List("sprites", sprites.str()), List("models", models.str()), List("polygons", polygons.str())
    };
    if (std::any_of(lists.begin(), lists.end(), [](const List& list){return list.IsLong();}))
        out << "local function add(list, part) for _, item in ipairs(part) do list[#list + 1] = item end end\n";
    for (const List& list : lists) list.WriteParts(out);
    // The file returns the effect.
    out << "return {\n    ticks = " << recording.ticks;
    if (recording.distance > 0) out << ",\n    distance = " << recording.distance;
    if (recording.caster_point >= 0){
        out << ",\n    " << (recording.caster_model_point ? "caster_model_point = " : "caster_point = ")
          << recording.caster_point;
    }
    out << ",\n    images = {\n";
    for (const Image& image : images){
        out << "        {name = " << Quote(image.name) << ", width = " << image.width << ", height = "
            << image.height << "},\n";
    }
    out << "    },\n    animations = {\n" << animations.str() << "    },\n    meshes = {\n" << meshes.str()
        << "    },\n";
    for (const List& list : lists) list.WriteField(out);
    out << "    flashes = {\n";
    for (const Recording::Flash& f : recording.flashes){
        out << "        {tick = " << f.tick << ", colour = {" << f.red / 255.0 << ", " << f.green / 255.0 << ", "
            << f.blue / 255.0 << "}, blend = " << f.blend << "},\n";
    }
    out << "    },\n    hits = {";
    for (size_t i = 0; i < recording.hits.size(); i ++) out << (i ? ", " : "") << recording.hits[i];
    out << "},\n    sounds = {\n";
    for (const Recording::Sound& s : recording.sounds){
        out << "        {tick = " << s.tick << ", ids = {";
        for (size_t i = 0; i < s.ids.size(); i ++) out << (i ? ", " : "") << s.ids[i];
        out << "}},\n";
    }
    out << "    },\n";
    if (!recording.creature.empty()){
        out << "    creature = {\n";
        for (const Recording::Creature& c : recording.creature){
            out << "        {tick = " << c.tick << ", position = {" << c.position[0] << ", " << c.position[1] << ", "
                << c.position[2] << "}, yaw = " << c.yaw << "},\n";
        }
        out << "    },\n";
    }
    if (!recording.knights.empty()){
        out << "    knights = {\n";
        for (const Recording::Knight& k : recording.knights)
            out << "        {tick = " << k.tick << ", number = " << k.number + 1 << "},\n";
        out << "    },\n";
    }
    if (!recording.camera.empty()){
        out << "    camera = {\n";
        for (const Recording::Camera& c : recording.camera){
            out << "        {tick = " << c.tick << ", position = {" << c.position[0] << ", " << c.position[1] << ", "
                << c.position[2] << "}, look = {" << c.look[0] << ", " << c.look[1] << ", " << c.look[2] << "}";
            if (c.position_follows) out << ", position_follows = true";
            if (c.look_follows) out << ", look_follows = true";
            out << "},\n";
        }
        out << "    },\n";
    }
    if (!recording.projection.empty()){
        out << "    projection = {\n";
        for (const Recording::Projection& p : recording.projection)
            out << "        {tick = " << p.tick << ", distance = " << p.distance << "},\n";
        out << "    },\n";
    }
    out << "}\n";
}
