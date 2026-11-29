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

#include "installer/effects/EffectRecorder.h"
#include <algorithm>
#include <cstdlib>
#include <stdexcept>
#include <utility>
#include "installer/effects/SpriteFile.h"
#include "installer/effects/X86Machine.h"

namespace{

    // Addresses of the 1998 executable.

    /** Table with the function of each magic effect. */
    constexpr uint32_t MAGIC_TABLE = 0x8F44B0;

    /** Effect runtime: reset, run one tick of both callback lists. */
    constexpr uint32_t RESET = 0x5BEE36;
    constexpr uint32_t RUN_MAIN = 0x5BEF8F;
    constexpr uint32_t RUN_SECOND = 0x5BF077;
    /** The callbacks only run while this isn't 0. */
    constexpr uint32_t RUNNING_FLAG = 0x99E85C;
    constexpr uint32_t MAIN_CALLBACKS = 0xBE3F08;
    constexpr unsigned int MAIN_CALLBACK_COUNT = 100;
    constexpr uint32_t SECOND_CALLBACKS = 0xBD2770;
    constexpr unsigned int SECOND_CALLBACK_COUNT = 10;

    /** Pointer to the object of the game. Files are only loaded if there is one. */
    constexpr uint32_t GAME_OBJECT = 0x99F688;

    /** The matrix of the camera, and the pointer to the state of the matrix unit. */
    constexpr uint32_t CAMERA_MATRIX = 0xBEE1E0;
    constexpr uint32_t MATRIX_UNIT = 0x900AD0;
    /**
     * Place of the flag that makes the matrix functions use floating point, as the game does with a graphics card.
     * The integer ones turn some things the other way.
     */
    constexpr uint32_t UNIT_FLOATING_POINT = 0x48;
    /** Places of the rotation (9 numbers of 16 bits) and the translation (3 of 32) in the matrix unit. */
    constexpr uint32_t UNIT_ROTATION = 0x10;
    constexpr uint32_t UNIT_TRANSLATION = 0x22;

    /** Data of the combatants. */
    constexpr uint32_t ACTORS = 0xBD2820;
    constexpr uint32_t ACTOR_SIZE = 0x1AEC;
    constexpr unsigned int ACTOR_COUNT = 10;
    /** Scale of the combatant, number of points of its model, and its size. */
    constexpr uint32_t ACTOR_SCALE = 0x0E;
    constexpr uint32_t ACTOR_POINTS = 0x18;
    constexpr uint32_t ACTOR_EXTENT = 0x1A;
    /** The points of the model used by the cameras and effects (16 bytes, starting in an odd address). */
    constexpr uint32_t ACTOR_MODEL_POINTS = 0x33;
    constexpr unsigned int MODEL_POINT_COUNT = 16;
    /** Position on the ground: x, and z 4 bytes after. */
    constexpr uint32_t ACTOR_POSITION = 0x16E;

    /** Functions of the game that the effects use, replaced here. */
    constexpr uint32_t RAND = 0x7A49C0;
    constexpr uint32_t INIT_LOAD = 0x6891D0;
    constexpr uint32_t BUILD_PATH = 0x5DFEA7;
    constexpr uint32_t LOAD_FILES = 0x6891F6;
    constexpr uint32_t GET_MODEL = 0x688905;
    constexpr uint32_t GET_TEXTURE = 0x688945;
    constexpr uint32_t GET_ANIMATION = 0x688985;
    constexpr uint32_t GET_MODEL_POINT = 0x5D2D70;
    constexpr uint32_t DRAW_SPRITE = 0x5D1F6B;
    constexpr uint32_t DRAW_MODEL = 0x5D1B14;
    constexpr uint32_t ADD_SCREEN_COLOUR = 0x5BD3A6;
    constexpr uint32_t SUBTRACT_SCREEN_COLOUR = 0x5BD3C6;
    constexpr uint32_t HIT = 0x5C00C8;
    constexpr uint32_t SOUND = 0x5BFF63;

    /** The target of the recordings: the first enemy. The caster is the first party member. */
    constexpr uint32_t TARGET = 4;
    constexpr uint32_t CASTER = 0;

    /**
     * Values given to the effect to see what it does with them: more points than any model, so the number it picks is
     * kept, and the sizes of the target, which must be small enough for the effects not to limit them.
     */
    constexpr uint16_t FAKE_POINTS = 30000;
    constexpr int FIRST_EXTENT = 400;
    constexpr int SECOND_EXTENT = 800;

    /** Number given for the model points: this plus the position in the list. As a signed byte it is negative. */
    constexpr uint8_t MODEL_POINT_MARK = 0x80;
    constexpr unsigned int FIRST_MODEL_POINT_NUMBER = 0xFF00 + MODEL_POINT_MARK;

    /** How far in front of the camera the scene is, so what moves along the view moves along its z. */
    constexpr int32_t CAMERA_DISTANCE = 1 << 22;
    /** Rotation of the turned camera, a quarter turn: its x is -z of the scene and its z is x. */
    constexpr int TURNED_CAMERA[9] = {0, 0, -4096, 0, 4096, 0, 4096, 0, 0};

    /** How much the target, and each point of its model, are moved to see what is placed on them. */
    constexpr int TARGET_SHIFT = 256;
    constexpr int POINT_SHIFT = 512;
    constexpr unsigned int MAX_POINTS = 60;

    /** Fake addresses of the loaded files. */
    constexpr uint32_t TEXTURES = X86Machine::SCRATCH + 0x1000;
    constexpr uint32_t ANIMATIONS = X86Machine::SCRATCH + 0x8000;
    constexpr uint32_t MODELS = X86Machine::SCRATCH + 0x10000;
    constexpr uint32_t SPRITE_HEADERS = X86Machine::SCRATCH + 0x18000;
    constexpr uint32_t FILE_SIZE = 0x100;
    constexpr unsigned int MAX_FILES = 64;
    /** Place, in the data of an animation, of the textures of its pages. */
    constexpr uint32_t ANIMATION_TEXTURES = 0x20;

    constexpr unsigned int MAX_TICKS = 900;

    /** Size of an entry of the file tables of the effects, in numbers: flags and size, and up to 4 names. */
    constexpr unsigned int TABLE_ENTRY = 5;

    /**
     * What one run of an effect draws, with the numbers as the matrix unit has them.
     */
    struct Run{

        struct Placed{
            std::array<int, 3> translation;
            std::array<int, 9> matrix;
        };

        Recording recording;
        /** One for each sprite and each model of the recording. */
        std::vector<Placed> sprites;
        std::vector<Placed> models;
        /** The points of the model asked, in order. */
        std::vector<unsigned int> points;
    };

    /**
     * Index of a loaded file from its fake address.
     */
    unsigned int FileIndex(uint32_t address, uint32_t base, const Recording& recording){
        const uint32_t index = (address - base) / FILE_SIZE;
        if (address < base || index >= recording.resources.size())
            throw std::runtime_error("The effect draws a file it didn't load.");
        return index;
    }

    int Signed(uint16_t value){return static_cast<int16_t>(value);}

    /**
     * Runs an effect.
     *
     * @param[in] exe The executable.
     * @param[in] function The function of the effect.
     * @param[in] extent Size of the target.
     * @param[in] shifted True to move the target and the points of its model apart.
     * @param[in] turned True to turn the camera.
     */
    Run RunEffect(
      const ExeImage& exe, const EffectRecorder::FileReader& files, uint32_t function, int extent, bool shifted,
      bool turned
    ){
        Run run;
        Recording& recording = run.recording;
        unsigned int tick = 0;
        uint32_t random = 1;
        std::string folder;
        X86Machine machine(exe);

        // The random numbers of the C library of the game.
        machine.Replace(RAND, [&](){
            random = random * 214013 + 2531011;
            return (random >> 16) & 0x7FFF;
        });
        machine.Replace(INIT_LOAD, [](){return 0u;});
        machine.Replace(BUILD_PATH, [&](){
            folder = machine.ReadString(machine.GetArgument(0));
            return 0u;
        });
        machine.Replace(LOAD_FILES, [&](){
            const uint32_t count = machine.GetArgument(0);
            const uint32_t table = machine.GetArgument(1);
            if (count > MAX_FILES - recording.resources.size()) throw std::runtime_error("Too many files.");
            // The handle of the files is the index of the first one plus 1.
            machine.WriteDword(machine.GetArgument(3), static_cast<uint32_t>(recording.resources.size()) + 1);
            for (uint32_t i = 0; i < count; i ++){
                const uint32_t entry = table + 4 * i * TABLE_ENTRY;
                Recording::Resource resource{folder, {}, machine.ReadWord(entry + 2)};
                for (uint32_t field = 1; field < TABLE_ENTRY; field ++){
                    const uint32_t name = machine.ReadDword(entry + 4 * field);
                    if (name != 0) resource.files.push_back(machine.ReadString(name));
                }
                // Effects ask how many frames their sprite files have, from the data of the loaded file.
                const uint32_t index = static_cast<uint32_t>(recording.resources.size());
                for (const std::string& name : resource.files){
                    if (name.size() < 4 || name.compare(name.size() - 4, 4, ".SPT") != 0) continue;
                    const SpriteFile sprite(files(folder, name));
                    const uint32_t header = SPRITE_HEADERS + index * FILE_SIZE;
                    machine.WriteDword(ANIMATIONS + index * FILE_SIZE, header);
                    machine.WriteDword(header + 4, static_cast<uint32_t>(sprite.GetFrames().size()));
                }
                recording.resources.push_back(resource);
            }
            return 0u;
        });
        const auto get_file = [&](uint32_t base){
            const uint32_t index = machine.GetArgument(0) + machine.GetArgument(1) - 1;
            if (index >= recording.resources.size())
                throw std::runtime_error("The effect uses a file it didn't load.");
            return base + index * FILE_SIZE;
        };
        machine.Replace(GET_MODEL, [&](){return get_file(MODELS);});
        machine.Replace(GET_TEXTURE, [&](){return get_file(TEXTURES);});
        machine.Replace(GET_ANIMATION, [&](){return get_file(ANIMATIONS);});
        machine.Replace(GET_MODEL_POINT, [&](){
            const unsigned int number = machine.GetArgument(1) & 0xFFFF;
            size_t known = std::find(run.points.begin(), run.points.end(), number) - run.points.begin();
            if (known == run.points.size()){
                if (known >= MAX_POINTS) throw std::runtime_error("The effect uses too many points.");
                run.points.push_back(number);
            }
            const uint32_t position = machine.GetArgument(2);
            const int value = shifted ? POINT_SHIFT * static_cast<int>(known + 1) : 0;
            for (unsigned int i = 0; i < 3; i ++)
                machine.WriteWord(position + 2 * i, static_cast<uint16_t>(value));
            return 0u;
        });
        // The camera is the identity or a quarter turn, and what is drawn is where the matrix unit says.
        const auto placed = [&](){
            const uint32_t unit = machine.ReadDword(MATRIX_UNIT);
            Run::Placed result{};
            for (unsigned int i = 0; i < 9; i ++)
                result.matrix[i] = Signed(machine.ReadWord(unit + UNIT_ROTATION + 2 * i));
            for (unsigned int i = 0; i < 3; i ++)
                result.translation[i] = static_cast<int32_t>(machine.ReadDword(unit + UNIT_TRANSLATION + 4 * i));
            return result;
        };
        machine.Replace(DRAW_SPRITE, [&](){
            const uint32_t description = machine.GetArgument(0);
            const uint32_t animation = machine.ReadDword(description);
            // Nothing is drawn without frames.
            if (animation != 0){
                // The effect gives the animation the textures of the pages of its sprite file.
                std::vector<unsigned int> pages;
                for (unsigned int i = 0; i < SpriteFile::MAX_PAGES; i ++){
                    const uint32_t texture = machine.ReadDword(animation + ANIMATION_TEXTURES + 4 * i);
                    if (texture == 0) break;
                    pages.push_back(FileIndex(texture, TEXTURES, recording));
                }
                // The highest bit of the frame says that the effect chooses the palette.
                const uint16_t frame = machine.ReadWord(description + 0xC);
                Recording::Sprite sprite{};
                sprite.tick = tick;
                sprite.animation = FileIndex(animation, ANIMATIONS, recording);
                sprite.texture = FileIndex(machine.ReadDword(description + 4), TEXTURES, recording);
                sprite.pages = pages;
                sprite.palette = (frame & 0x8000) ? machine.ReadWord(description + 0xE) >> 6 : -1;
                sprite.frame = frame & 0x7FFFu;
                sprite.colour = machine.ReadDword(description + 8);
                recording.sprites.push_back(sprite);
                run.sprites.push_back(placed());
            }
            // The function returns where the next drawing command goes.
            return machine.GetArgument(3);
        });
        machine.Replace(DRAW_MODEL, [&](){
            const uint32_t description = machine.GetArgument(0);
            const uint32_t model = machine.ReadDword(description);
            if (model != 0){
                const uint32_t flags = machine.ReadDword(description + 4);
                Run::Placed place = placed();
                // The first bits of the flags mirror the axes of the model.
                for (unsigned int i = 0; i < 9; i ++)
                    if (flags & (1u << (i % 3))) place.matrix[i] = -place.matrix[i];
                const int brightness = Signed(machine.ReadWord(description + 0xA));
                const uint16_t clut = machine.ReadWord(description + 0xE);
                Recording::Model draw{};
                draw.tick = tick;
                draw.resource = FileIndex(model, MODELS, recording);
                // Two ways to give the brightness (0x5D1BF3 and 0x4292B3).
                if (flags & 0x80) draw.brightness = (brightness >> 4) < 256 ? 255 - std::max(brightness >> 4, 0) : 0;
                else draw.brightness = std::min(std::max(brightness, 0) * 2, 255);
                draw.page = machine.ReadWord(description + 0xC);
                draw.scroll = machine.ReadWord(description + 8);
                draw.palette = clut != 0 ? clut >> 6 : -1;
                recording.models.push_back(draw);
                run.models.push_back(place);
            }
            return machine.GetArgument(3);
        });
        const auto screen_colour = [&](unsigned int blend){
            recording.flashes.push_back({
              tick, static_cast<uint8_t>(machine.GetArgument(0)), static_cast<uint8_t>(machine.GetArgument(1)),
              static_cast<uint8_t>(machine.GetArgument(2)), blend
            });
            return 0u;
        };
        machine.Replace(ADD_SCREEN_COLOUR, [&](){return screen_colour(1);});
        machine.Replace(SUBTRACT_SCREEN_COLOUR, [&](){return screen_colour(2);});
        machine.Replace(HIT, [&](){
            recording.hits.push_back(tick);
            return 0u;
        });
        machine.Replace(SOUND, [&](){
            recording.sounds.push_back({tick, machine.GetArgument(0), machine.GetArgument(1), machine.GetArgument(2)});
            return 0u;
        });

        for (unsigned int i = 0; i < ACTOR_COUNT; i ++){
            const uint32_t actor = ACTORS + i * ACTOR_SIZE;
            machine.WriteWord(actor + ACTOR_SCALE, 4096);
            machine.WriteWord(actor + ACTOR_POINTS, FAKE_POINTS);
            machine.WriteWord(actor + ACTOR_EXTENT, static_cast<uint16_t>(extent));
            machine.WriteWord(actor + ACTOR_POSITION, static_cast<uint16_t>(shifted ? TARGET_SHIFT : 0));
            machine.WriteWord(actor + ACTOR_POSITION + 4, 0);
            for (unsigned int p = 0; p < MODEL_POINT_COUNT; p += 2){
                // Written in pairs, from the even address before the first one.
                const uint32_t address = actor + ACTOR_MODEL_POINTS + p;
                machine.WriteByte(address, static_cast<uint8_t>(MODEL_POINT_MARK + p));
                machine.WriteByte(address + 1, static_cast<uint8_t>(MODEL_POINT_MARK + p + 1));
            }
        }
        machine.Call(RESET);
        machine.WriteDword(machine.ReadDword(MATRIX_UNIT) + UNIT_FLOATING_POINT, 1);
        for (unsigned int i = 0; i < 9; i ++){
            const int value = turned ? TURNED_CAMERA[i] : (i % 4 == 0 ? 4096 : 0);
            machine.WriteWord(CAMERA_MATRIX + 2 * i, static_cast<uint16_t>(value));
        }
        for (unsigned int i = 0; i < 3; i ++)
            machine.WriteDword(CAMERA_MATRIX + 0x12 + 4 * i, i == 2 ? CAMERA_DISTANCE : 0);
        machine.WriteDword(RUNNING_FLAG, 1);
        machine.WriteDword(GAME_OBJECT, X86Machine::SCRATCH);
        machine.Call(function, {1u << TARGET, CASTER});

        const auto running = [&](){
            for (unsigned int i = 0; i < MAIN_CALLBACK_COUNT; i ++)
                if (machine.ReadDword(MAIN_CALLBACKS + 4 * i) != 0) return true;
            for (unsigned int i = 0; i < SECOND_CALLBACK_COUNT; i ++)
                if (machine.ReadDword(SECOND_CALLBACKS + 4 * i) != 0) return true;
            return false;
        };
        for (; running(); tick ++){
            if (tick >= MAX_TICKS) throw std::runtime_error("The effect doesn't end.");
            machine.Call(RUN_MAIN);
            machine.Call(RUN_SECOND);
        }
        recording.ticks = tick;
        return run;
    }

    /**
     * Where something is in the scene, how far it was moved along the view, and its matrix.
     */
    struct Solved{
        std::array<int, 3> position;
        int depth;
        std::array<int, 9> matrix;
        bool facing;
    };

    /**
     * Takes the camera out of what was drawn, from the runs with both cameras.
     */
    Solved Solve(const Run::Placed& straight, const Run::Placed& turned){
        // The turned camera sees the z of the scene as -x, so both positions give it and the movement along the view.
        const int z = -turned.translation[0];
        const int depth = straight.translation[2] - CAMERA_DISTANCE - z;
        const int other = turned.translation[2] - CAMERA_DISTANCE - straight.translation[0];
        if (std::abs(depth - other) > 16 || std::abs(depth) > 0x8000
          || std::abs(straight.translation[1] - turned.translation[1]) > 2)
            throw std::runtime_error("The effect draws things in an unsupported place.");
        Solved result{{straight.translation[0], straight.translation[1], z}, depth, straight.matrix, true};
        // What is turned by the camera is in the scene, what isn't faces the camera.
        bool same = true, follows = true;
        for (unsigned int row = 0; row < 3; row ++){
            for (unsigned int column = 0; column < 3; column ++){
                int product = 0;
                for (unsigned int i = 0; i < 3; i ++)
                    product += TURNED_CAMERA[3 * row + i] / 4096 * straight.matrix[3 * i + column];
                const int value = turned.matrix[3 * row + column];
                same = same && std::abs(value - straight.matrix[3 * row + column]) <= 4;
                follows = follows && std::abs(value - product) <= 4;
            }
        }
        if (!same && !follows) throw std::runtime_error("The effect turns things in an unsupported way.");
        result.facing = same;
        return result;
    }

    /**
     * A number from its values with the two sizes of the target.
     */
    Recording::Value Fit(int first, int second){
        const double slope = static_cast<double>(second - first) / (SECOND_EXTENT - FIRST_EXTENT);
        return {first - slope * FIRST_EXTENT, slope};
    }

    /**
     * Finds what a place depends on.
     *
     * @param[in] first Position in the run with the first size.
     * @param[in] second Position with the second size.
     * @param[in] shifted Position with the first size, and the target and its points moved.
     * @param[in] points The points asked by the effect.
     */
    Recording::Place FitPlace(
      const std::array<int, 3>& first, const std::array<int, 3>& second, const std::array<int, 3>& shifted,
      const std::vector<unsigned int>& points
    ){
        Recording::Place place{Recording::Place::Anchor::TARGET, 0, {}, {}};
        // The point that each axis follows, from 1. 0 for the target.
        std::array<unsigned int, 3> follows{};
        unsigned int point = 0;
        for (unsigned int i = 0; i < 3; i ++){
            place.offset[i] = Fit(first[i], second[i]);
            const int moved = shifted[i] - first[i];
            // The target is only moved on the ground: its height is the one of the ground.
            if (std::abs(moved - (i == 1 ? 0 : TARGET_SHIFT)) <= 8) continue;
            const int number = (moved + POINT_SHIFT / 2) / POINT_SHIFT;
            if (number <= 0 || std::abs(moved - number * POINT_SHIFT) > 8 || static_cast<size_t>(number) > points.size())
                throw std::runtime_error("The effect places things that don't follow the target.");
            follows[i] = number;
            if (point != 0 && point != follows[i])
                throw std::runtime_error("The effect places things between several points.");
            point = follows[i];
        }
        if (point == 0) return place;
        for (unsigned int i = 0; i < 3; i ++) place.from_target[i] = follows[i] == 0;
        const unsigned int number = points[point - 1];
        if (number >= FIRST_MODEL_POINT_NUMBER && number < FIRST_MODEL_POINT_NUMBER + MODEL_POINT_COUNT){
            place.anchor = Recording::Place::Anchor::MODEL_POINT;
            place.index = number - FIRST_MODEL_POINT_NUMBER;
        }
        else{
            place.anchor = Recording::Place::Anchor::POINT;
            place.index = number;
        }
        return place;
    }
}

EffectRecorder::EffectRecorder(const ExeImage& exe, FileReader files): exe_(exe), files_(std::move(files)){
    // All the functions used must start where they do in the supported executable (push ebp; mov ebp, esp).
    for (uint32_t function : {
      RESET, RUN_MAIN, RUN_SECOND, BUILD_PATH, LOAD_FILES, GET_MODEL, GET_TEXTURE, GET_ANIMATION, GET_MODEL_POINT,
      DRAW_SPRITE, DRAW_MODEL, ADD_SCREEN_COLOUR, SUBTRACT_SCREEN_COLOUR, HIT, SOUND
    }){
        if ((exe.ReadDword(function) & 0xFFFFFF) != 0xEC8B55)
            throw std::runtime_error("Unsupported version of ff7.exe.");
    }
    if (exe.ReadDword(MAGIC_TABLE + 4 * 27) != 0x5B9810) throw std::runtime_error("Unsupported version of ff7.exe.");
}

const std::vector<unsigned int>& EffectRecorder::GetSupportedEffects(){
    // The spells of Fire, Ice and Bolt, but Ice3 (32), which draws shapes of its own.
    static const std::vector<unsigned int> effects = {27, 28, 29, 30, 31, 33, 34, 35};
    return effects;
}

Recording EffectRecorder::RecordMagic(unsigned int effect) const{
    const std::vector<unsigned int>& supported = GetSupportedEffects();
    if (std::find(supported.begin(), supported.end(), effect) == supported.end())
        throw std::runtime_error("Magic effect " + std::to_string(effect) + " can't be recorded yet.");

    // The effect runs with two sizes of the target, and with the target and its points moved, to know what
    // depends on each thing. All of it with two cameras, to take the camera out.
    const uint32_t function = exe_.ReadDword(MAGIC_TABLE + 4 * effect);
    std::vector<Run> runs;
    for (unsigned int i = 0; i < 6; i ++){
        runs.push_back(RunEffect(
          exe_, files_, function, i / 2 == 1 ? SECOND_EXTENT : FIRST_EXTENT, i / 2 == 2, i % 2 == 1
        ));
    }
    const Run& first = runs[0];
    for (const Run& run : runs){
        if (run.sprites.size() != first.sprites.size() || run.models.size() != first.models.size()
          || run.recording.ticks != first.recording.ticks || run.points != first.points)
            throw std::runtime_error("The effect changes with the target or the camera in an unsupported way.");
    }

    Recording recording = first.recording;
    const auto fit = [&](Recording::Drawing& drawing, std::vector<Run::Placed> Run::* list, size_t i){
        std::array<Solved, 3> solved;
        for (unsigned int s = 0; s < 3; s ++)
            solved[s] = Solve((runs[2 * s].*list)[i], (runs[2 * s + 1].*list)[i]);
        drawing.place = FitPlace(solved[0].position, solved[1].position, solved[2].position, first.points);
        drawing.depth = Fit(solved[0].depth, solved[1].depth);
        for (unsigned int m = 0; m < 9; m ++) drawing.matrix[m] = Fit(solved[0].matrix[m], solved[1].matrix[m]);
        drawing.facing = solved[0].facing;
    };
    for (size_t i = 0; i < recording.sprites.size(); i ++) fit(recording.sprites[i], &Run::sprites, i);
    for (size_t i = 0; i < recording.models.size(); i ++) fit(recording.models[i], &Run::models, i);
    if (recording.sprites.empty() && recording.models.empty())
        throw std::runtime_error("The effect didn't draw anything.");
    return recording;
}
