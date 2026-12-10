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
#include <cctype>
#include <cmath>
#include <numeric>
#include <cstdlib>
#include <stdexcept>
#include <utility>
#include "installer/effects/SpriteFile.h"
#include "installer/effects/X86Machine.h"

namespace{

    // Addresses of the 1998 executable.

    /** Table with the function of each magic effect. */
    constexpr uint32_t MAGIC_TABLE = 0x8F44B0;
    /** Table with the function of each enemy skill. */
    constexpr uint32_t ENEMY_SKILL_TABLE = 0x8F4588;

    /**
     * Table with the function of each effect of the enemy attacks (command 32). It ends where the one of the limits
     * starts (0x8F4860).
     */
    constexpr uint32_t ENEMY_ATTACK_TABLE = 0x8F45E8;
    constexpr unsigned int ENEMY_ATTACK_COUNT = (0x8F4860 - ENEMY_ATTACK_TABLE) / 4;

    /** Table with the function of each effect of the limit breaks (command 20). */
    constexpr uint32_t LIMIT_TABLE = 0x8F4860;
    constexpr unsigned int LIMIT_COUNT = 80;

    /** Effect runtime: reset, run one tick of both callback lists. */
    constexpr uint32_t RESET = 0x5BEE36;
    constexpr uint32_t RUN_MAIN = 0x5BEF8F;
    constexpr uint32_t RUN_SECOND = 0x5BF077;
    /** The impacts, and some parts of other effects, have their callbacks in a third list, with its own function. */
    constexpr uint32_t RUN_IMPACTS = 0x5BF132;
    constexpr uint32_t IMPACT_CALLBACKS = 0xBEC860;
    constexpr unsigned int IMPACT_CALLBACK_COUNT = 60;
    /** Ticks without anything new after which what is left in the third list isn't waited for. */
    constexpr unsigned int IMPACT_IDLE_TICKS = 60;
    /**
     * Tifa's limits: their effect only loads the files, and the animation scripts call one function for each hit,
     * one after the other in the executable.
     */
    constexpr unsigned int TIFA_LIMIT_EFFECT = 21;
    constexpr uint32_t TIFA_HITS = 0x4E1597;
    constexpr uint32_t TIFA_HIT_SIZE = 0x17;
    constexpr unsigned int TIFA_HIT_COUNT = 7;
    /** Shows an impact on an actor: actor and number of the impact. */
    constexpr uint32_t SHOW_IMPACT = 0x438BA6;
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
    /** The action of a combatant: the command (2 is magic) and the number of its effect. */
    constexpr uint32_t ACTOR_EFFECT = 0x2A;
    constexpr uint32_t ACTOR_COMMAND = 0x2B;
    constexpr uint8_t MAGIC_COMMAND = 2;
    constexpr uint8_t ENEMY_SKILL_COMMAND = 13;
    /** The enemy skills that don't draw shapes that can be recorded. */
    constexpr unsigned int DEATH_SENTENCE = 20;
    constexpr unsigned int ROULETTE = 21;
    /** The enemy attack effect of Sephiroth's Super Nova. */
    constexpr unsigned int SUPER_NOVA = 143;
    constexpr uint8_t ENEMY_ATTACK_COMMAND = 32;
    constexpr uint8_t LIMIT_COMMAND = 20;
    /** The skills that use the caster are recorded with it this far from the target, and this tall. */
    constexpr int CASTER_DISTANCE = 3000;
    constexpr int CASTER_HEIGHT = 400;
    /** Who is acting (a byte), and the combatants it targets (a bit each). */
    constexpr uint32_t ACTING = 0xBD2820;
    constexpr uint32_t TARGETS = 0xBEE7A8;
    /** Masks of the actors that can be picked at random, and of the ones that are not. */
    constexpr uint32_t HITTABLE_ACTORS = 0x999F44;
    constexpr uint32_t EXCLUDED_ACTORS = 0x999F52;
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
    /** Gets the matrix of a bone: actor, bone and result. */
    constexpr uint32_t GET_BONE = 0x429328;
    /** The actor of the creature of a summon. */
    constexpr uint32_t CREATURE = 3;
    /**
     * Queues a command for the battle, and returns it to be filled: 1 shows the creature (position at 4) and 2
     * removes it.
     */
    constexpr uint32_t BATTLE_COMMAND = 0x5BFA10;
    constexpr uint32_t SHOW_CREATURE = 1;
    constexpr uint32_t REMOVE_CREATURE = 2;
    constexpr uint32_t COMMAND_POSITION = 4;
    /** The direction of the creature, or the number of the knight. */
    constexpr uint32_t COMMAND_VALUE = 0x10;
    constexpr uint32_t SHOW_KNIGHT = 10;
    constexpr unsigned int KNIGHT_COUNT = 13;
    /** The direction in which a creature faces the targets. */
    constexpr int FACING_TARGETS = 2048;
    constexpr uint32_t COMMAND_DATA = X86Machine::SCRATCH + 0x20000;
    constexpr uint32_t ACTOR_YAW = 0x168;
    /** Where the cameras of the summons put the camera, and the point it looks at. */
    constexpr uint32_t SUMMON_CAMERA_POSITION = 0xBE3808;
    constexpr uint32_t SUMMON_CAMERA_LOOK = 0xBEC850;
    /** A value those never have, to know if the effect moves the camera. */
    constexpr uint16_t NO_CAMERA = 0x7FFF;
    /**
     * The projection distance of the battle (the H of the PlayStation), and the one it has when the battle starts
     * (0x429ACB). The battle gives it to the renderer every frame (0x42D8A1); some effects change it.
     */
    constexpr uint32_t PROJECTION_DISTANCE = 0xBF762C;
    constexpr uint16_t DEFAULT_PROJECTION_DISTANCE = 0x200;
    /** The heights of what follows the creature are marked this much higher. */
    constexpr int FOLLOW_MARK = 20000;
    /**
     * The matrix of the root of every actor: its rotation (9 numbers of 2 bytes) and, at 0x12, its position (3 of
     * 4 bytes). Some effects place things with it, like what is formed at the weapon of the caster.
     */
    constexpr uint32_t ACTOR_MATRICES = 0xBD24E0;
    constexpr uint32_t ACTOR_MATRIX_SIZE = 0x40;
    /** The enemy skill that shows a creature. */
    constexpr unsigned int CHOCOBUCKLE = 18;
    /** The jump table of the switch of the summons, and where each case calls its function. */
    constexpr uint32_t SUMMON_TABLE = 0x5C1267;
    constexpr uint32_t SUMMON_CALL = 16;
    constexpr uint32_t DRAW_SPRITE = 0x5D1F6B;
    constexpr uint32_t DRAW_MODEL = 0x5D1B14;
    constexpr uint32_t DRAW_SQUARE = 0x5D2532;
    /** Gets one of the textures that are loaded for all the effects, by number from 1 (0x428470). */
    constexpr uint32_t GET_SHARED_TEXTURE = 0x428470;
    constexpr unsigned int SHARED_TEXTURES = 3;
    constexpr uint32_t ADD_SCREEN_COLOUR = 0x5BD3A6;
    constexpr uint32_t SUBTRACT_SCREEN_COLOUR = 0x5BD3C6;
    constexpr uint32_t HIT = 0x5C00C8;
    constexpr uint32_t SOUND = 0x5BFF63;

    /**
     * Polygons made by the effects, as the ones of the original hardware: their corners are put on the screen by
     * these functions (1, 1, 1, 3 and 4 points), which leave them in fixed places, and then the polygon is
     * submitted.
     */
    constexpr uint32_t PROJECT_FIRST = 0x666FCD;
    constexpr uint32_t PROJECT_SECOND = 0x667052;
    constexpr uint32_t PROJECT_FOURTH = 0x6670D7;
    constexpr uint32_t PROJECT_THREE = 0x66715C;
    constexpr uint32_t PROJECT_FOUR = 0x6672BF;
    constexpr uint32_t SUBMIT_POLYGON = 0x669EEE;
    /** Where the corners are left on the screen, in order: four numbers each. */
    constexpr uint32_t CORNERS[4] = {0xD80C78, 0xD80C68, 0xD80C98, 0xD80C88};
    /** The depth of the last projected point. */
    constexpr uint32_t DEPTH = 0xD80BDC;
    /** Not 0 while polygons are drawn on the screen, with no projection. */
    constexpr uint32_t SCREEN_POLYGONS = 0xD80CC0;
    /**
     * The depth of every corner of a polygon on the screen, and the number that divides its position (0x666A17).
     * The flag is not 0 while every corner has its own.
     */
    constexpr uint32_t CORNER_DEPTHS[4] = {0xD80CC4, 0xD80CC8, 0xD80CCC, 0xD80CD0};
    constexpr uint32_t CORNER_DIVISORS[4] = {0x9029B8, 0x9029BC, 0x9029C0, 0x9029C4};
    constexpr uint32_t DEPTH_PER_CORNER = 0xD80CD4;
    /** How the polygons that let see through are blended. */
    constexpr uint32_t POLYGON_BLEND = 0x9029CC;
    /**
     * Sets something of one of the materials of the renderer: used to give textures to the polygons. Its arguments
     * are what is set, the material and the value.
     */
    constexpr uint32_t SET_MATERIAL = 0x666D6A;
    constexpr unsigned int MATERIALS = 8;
    /** The materials of the polygons that don't let see through, and of the ones that add or average. */
    constexpr unsigned int OPAQUE_MATERIAL = 4;
    constexpr unsigned int ADDING_MATERIAL = 1;
    constexpr unsigned int AVERAGE_MATERIAL = 0;
    /** Set up the matrix of the renderer. */
    constexpr uint32_t RENDERER_MATRIX = 0x666D40;
    constexpr uint32_t RENDERER_ROTATION = 0x666D11;
    constexpr uint32_t RENDERER_PROJECTION = 0x666D29;
    /** Gets the errors of the last projection. */
    constexpr uint32_t PROJECTION_ERRORS = 0x66750E;
    /** Loading and freeing of sounds, which use Windows. */
    constexpr uint32_t LOAD_SOUNDS = 0x73F54D;
    constexpr uint32_t FREE_SOUND = 0x73BF7B;
    /** The sound commands that play all the sounds of a slot (see 0x5BFF63 and 0x73F5C4). */
    constexpr uint32_t FIRST_SLOT_COMMAND = 0x21;
    constexpr uint32_t LAST_SLOT_COMMAND = 0x23;
    constexpr unsigned int SOUND_SLOTS = 16;
    constexpr unsigned int SLOT_SOUNDS = 4;
    constexpr uint32_t SOUND_COUNT = 750;
    /** Used by the shared function of some effects: they use the screen and load the files of their cameras. */
    constexpr uint32_t CLEAR_SCREEN = 0x429292;
    constexpr uint32_t LOAD_CAMERA = 0x5C0C10;
    constexpr uint32_t USE_CAMERA = 0x429308;
    /** Changes how the model of a combatant looks: it needs the model, and isn't recorded. */
    constexpr uint32_t CHANGE_MODEL_LOOK = 0x4308F1;
    /**
     * Gets where a point is on the screen, with the matrix of the renderer: its arguments are the point and where
     * the screen position, a factor and the errors go.
     */
    constexpr uint32_t PROJECT_ON_SCREEN = 0x662D3E;
    /** Some summons load and draw their sky with the renderer: not recorded. */
    constexpr uint32_t LOAD_SKY = 0x67DF89;
    constexpr uint32_t DRAW_SKY = 0x67DF6E;
    constexpr uint32_t CREATE_SKY = 0x67E2AB;
    /** Draw the two parts of the sky of Bahamut ZERO. */
    constexpr uint32_t DRAW_SKY_MODEL = 0x487FC5;
    constexpr uint32_t DRAW_SKY_POLYGONS = 0x488E12;
    /** The memory allocator of the game: count, size, and the file and line that ask. */
    constexpr uint32_t ALLOCATE = 0x65FA29;
    constexpr uint32_t RELEASE = 0x65F610;
    /** Where the allocated memory goes, in the free memory of the machine. */
    constexpr uint32_t HEAP = X86Machine::SCRATCH + 0x40000;
    /** Prepares something in the renderer. */
    constexpr uint32_t PREPARE_RENDERER = 0x42989E;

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
    /**
     * What both cameras see in the same place is beside the target if it's this near the depth of the scene, and
     * placed from the camera if not, in front of it by at least VIEW_NEAR.
     */
    constexpr int32_t BESIDE_DEPTH = 0x8000;
    constexpr int32_t VIEW_NEAR = 64;
    /** Rotation of the turned camera, a quarter turn: its x is -z of the scene and its z is x. */
    constexpr int TURNED_CAMERA[9] = {0, 0, -4096, 0, 4096, 0, 4096, 0, 0};

    /** How much the target, and each point of its model, are moved to see what is placed on them. */
    constexpr int TARGET_SHIFT = 256;
    constexpr int POINT_SHIFT = 512;
    constexpr unsigned int MAX_POINTS = 60;
    /**
     * Number of points for the effects that pick more than {@see MAX_POINTS} of them, usually at random: they get
     * fewer to choose from. The game takes the number modulo the points of the model anyway.
     */
    constexpr uint16_t FEW_POINTS = 48;

    /** Fake addresses of the loaded files. */
    constexpr uint32_t TEXTURES = X86Machine::SCRATCH + 0x1000;
    constexpr uint32_t ANIMATIONS = X86Machine::SCRATCH + 0x8000;
    constexpr uint32_t MODELS = X86Machine::SCRATCH + 0x10000;
    constexpr uint32_t SPRITE_HEADERS = X86Machine::SCRATCH + 0x18000;
    constexpr uint32_t FILE_SIZE = 0x100;
    constexpr unsigned int MAX_FILES = 64;
    /** Place, in the data of an animation, of the textures of its pages. */
    constexpr uint32_t ANIMATION_TEXTURES = 0x20;

    constexpr unsigned int MAX_TICKS = 20000;
    /** Number of scripts of the table of the impacts (0x7B9098). */
    constexpr unsigned int IMPACT_COUNT = 72;
    /**
     * The bones of the creature of a summon that an effect asks are put this high, one this much over the previous
     * one, to know what follows each. Effects keep positions in 16 bits, so only a few fit.
     */
    constexpr int BONE_MARK = 12000;
    constexpr int BONE_STEP = 400;
    constexpr unsigned int BONE_COUNT = 48;
    /** The models have fewer bones than this. */
    constexpr uint32_t MAX_BONE_NUMBER = 128;
    /**
     * In the runs that move the target, what follows the creature is also moved up this much: that tells it apart
     * from what is that high in the scene.
     */
    constexpr int CREATURE_SHIFT = 128;
    constexpr uint32_t PROJECTED_DEPTH = 1000;

    /** Size of an entry of the file tables of the effects, in numbers: flags and size, and up to 4 names. */
    constexpr unsigned int TABLE_ENTRY = 5;
    /** The names of the files are in the executable: smaller values are not addresses. */
    constexpr uint32_t MIN_NAME_ADDRESS = 0x400000;

    /** What an effect is of. */
    using Kind = EffectKind;

    /** True for the effects of the limit breaks. */
    bool IsLimit(Kind kind){
        return kind == Kind::LIMIT || kind == Kind::LIMIT_HIT;
    }

    /**
     * True for the effects that have parts in the third list of callbacks: the impacts, the hits of Tifa's limits
     * and the limits that draw nothing or don't end without it (Blade Beam, Finishing Touch, 69 and 79). Other
     * effects also add things to it, but they are not run: with them a few of those effects fail.
     */
    bool UsesImpactList(unsigned int effect, Kind kind){
        if (kind == Kind::IMPACT || kind == Kind::LIMIT_HIT) return true;
        return kind == Kind::LIMIT && (effect == 2 || effect == 5 || effect == 69 || effect == 79);
    }

    /**
     * How far the caster is in the directed effects. Tifa runs to her target before the hits of her limits, so
     * those are recorded with her about as close as she gets.
     */
    int CasterDistance(Kind kind){
        constexpr int MELEE_DISTANCE = 300;
        return kind == Kind::LIMIT_HIT ? MELEE_DISTANCE : CASTER_DISTANCE;
    }

    /** True for the kinds whose effects can go from the caster to where the targets are. */
    bool CanBeDirected(Kind kind){
        return kind == Kind::ENEMY_SKILL || kind == Kind::ENEMY_ATTACK || IsLimit(kind);
    }

    /**
     * What one run of an effect draws, with the numbers as the matrix unit has them.
     */
    struct Run{

        struct Placed{
            std::array<int, 3> translation;
            std::array<int, 9> matrix;
        };

        /** A polygon, where the camera sees its corners and the matrix unit when it was drawn. */
        struct PlacedPolygon{
            Recording::Polygon data;
            std::array<std::array<int, 3>, 4> corners;
            Placed unit;
        };

        Recording recording;
        /** One for each sprite and each model of the recording. */
        std::vector<Placed> sprites;
        std::vector<Placed> models;
        std::vector<PlacedPolygon> polygons;
        /** The points of the model asked, in order. */
        std::vector<unsigned int> points;
        /** The bones of the creature of a summon asked, in order. */
        std::vector<unsigned int> bones;
        /** True if the effect asked for a point of the caster. */
        bool uses_caster = false;
        /** The first point of the caster it asked, -1 if none. */
        int caster_point = -1;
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
     * Gets the function of a summon from the switch that calls them (0x5C0DBB): the code of every case pushes the
     * two arguments and calls it.
     */
    uint32_t SummonFunction(const ExeImage& exe, unsigned int effect){
        const uint32_t call = exe.ReadDword(SUMMON_TABLE + 4 * effect) + SUMMON_CALL;
        if ((exe.ReadDword(call) & 0xFF) != 0xE8) throw std::runtime_error("Unsupported version of ff7.exe.");
        return call + 5 + exe.ReadDword(call + 1);
    }

    /** The function of an effect in the table of its kind. Only for the kinds that have one. */
    uint32_t TableFunction(const ExeImage& exe, Kind kind, unsigned int number){
        return exe.ReadDword((
          kind == Kind::ENEMY_SKILL ? ENEMY_SKILL_TABLE
          : kind == Kind::ENEMY_ATTACK ? ENEMY_ATTACK_TABLE
          : IsLimit(kind) ? LIMIT_TABLE : MAGIC_TABLE
        ) + 4 * number);
    }

    /**
     * Runs an effect.
     *
     * @param[in] exe The executable.
     * @param[in] function The function of the effect.
     * @param[in] extent Size of the target.
     * @param[in] shifted True to move the target and the points of its model apart.
     * @param[in] turned True to turn the camera.
     * @param[in] directed True to put the caster away from the target.
     * @param[in] point_count Number of points the models say they have.
     * @param[out] too_many_points Set if it fails because it asks for more points than can be told apart.
     */
    Run RunEffect(
      const ExeImage& exe, const EffectRecorder::FileReader& files, unsigned int effect, Kind kind, int extent,
      bool shifted, bool turned, bool directed, uint16_t point_count, bool& too_many_points
    ){
        const bool summon = kind == Kind::SUMMON;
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
        // Makes the table of flags per actor of an enemy attack (147): an empty one in scratch memory.
        machine.Replace(0x455690, [](){return X86Machine::SCRATCH + 0x6000;});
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
                    // Some entries have a number (flags) in the place of the last names.
                    if (name >= MIN_NAME_ADDRESS) resource.files.push_back(machine.ReadString(name));
                }
                // Effects ask how many frames their sprite files have, from the data of the loaded file.
                const uint32_t index = static_cast<uint32_t>(recording.resources.size());
                for (const std::string& name : resource.files){
                    if (name.size() < 4 || !std::equal(name.end() - 4, name.end(), ".SPT", [](char a, char b){
                      return std::toupper(static_cast<unsigned char>(a)) == b;
                    })) continue;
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
            // The cameras follow the creature of a summon.
            if (summon && machine.GetArgument(0) == CREATURE){
                const uint32_t actor = ACTORS + CREATURE * ACTOR_SIZE;
                const uint32_t result = machine.GetArgument(2);
                for (unsigned int i = 0; i < 3; i ++){
                    const int value = Signed(machine.ReadWord(actor + ACTOR_POSITION + 2 * i));
                    const int mark = FOLLOW_MARK + (shifted ? CREATURE_SHIFT : 0);
                    machine.WriteWord(result + 2 * i, static_cast<uint16_t>(value - (i == 1 ? mark : 0)));
                }
                return 0u;
            }
            const unsigned int number = machine.GetArgument(1) & 0xFFFF;
            if (CanBeDirected(kind) && machine.GetArgument(0) == CASTER){
                run.uses_caster = true;
                if (run.caster_point < 0) run.caster_point = static_cast<int>(number);
                if (directed){
                    const uint32_t result = machine.GetArgument(2);
                    machine.WriteWord(result, 0);
                    machine.WriteWord(result + 2, static_cast<uint16_t>(-CASTER_HEIGHT));
                    machine.WriteWord(result + 4, static_cast<uint16_t>(CasterDistance(kind)));
                    return 0u;
                }
            }
            size_t known = std::find(run.points.begin(), run.points.end(), number) - run.points.begin();
            if (known == run.points.size()){
                if (known >= MAX_POINTS){
                    too_many_points = true;
                    throw std::runtime_error("The effect uses too many points.");
                }
                run.points.push_back(number);
            }
            const uint32_t position = machine.GetArgument(2);
            const int shift = shifted ? POINT_SHIFT * static_cast<int>(known + 1) : 0;
            // The points are over the ground, as high as the size of the target: some effects divide by their
            // height.
            for (unsigned int i = 0; i < 3; i ++)
                machine.WriteWord(position + 2 * i, static_cast<uint16_t>(shift - (i == 1 ? extent : 0)));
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
                // Some effects draw with a model as if it were a sprite file: it has no frames.
                const unsigned int animation_index = FileIndex(animation, ANIMATIONS, recording);
                bool has_frames = false;
                for (const std::string& file : recording.resources.at(animation_index).files)
                    has_frames = has_frames || (file.size() > 4 && (file.compare(file.size() - 4, 4, ".SPT") == 0
                      || file.compare(file.size() - 4, 4, ".spt") == 0));
                if (!has_frames) return machine.GetArgument(3);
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
        machine.Replace(GET_SHARED_TEXTURE, [&](){
            const uint32_t number = machine.GetArgument(0);
            if (number < 1 || number > SHARED_TEXTURES)
                throw std::runtime_error("The effect uses an unknown shared texture.");
            // The ones loaded in the battles (0x428740), added to the files of the effect when first used.
            const std::string name = "SEFFECT" + std::to_string(number) + ".TIM";
            uint32_t index = 0;
            while (index < recording.resources.size() && recording.resources[index].files != std::vector<std::string>{name})
                index ++;
            if (index == recording.resources.size()){
                if (index >= MAX_FILES) throw std::runtime_error("Too many files.");
                recording.resources.push_back({"", {name}, 0});
            }
            return TEXTURES + index * FILE_SIZE;
        });
        machine.Replace(DRAW_SQUARE, [&](){
            // x, y (units of 8), u, v, w, h (bytes), colour, texture page, palette and texture.
            const uint32_t description = machine.GetArgument(0);
            const uint32_t texture = machine.ReadDword(description + 0x10);
            if (texture != 0){
                Recording::Sprite sprite{};
                sprite.tick = tick;
                sprite.square = true;
                sprite.texture = FileIndex(texture, TEXTURES, recording);
                sprite.palette = -1;
                const uint32_t corner = machine.ReadDword(description + 4);
                sprite.quad = {
                  0, Signed(machine.ReadWord(description)), Signed(machine.ReadWord(description + 2)),
                  static_cast<int>(corner & 0xFF), static_cast<int>((corner >> 8) & 0xFF),
                  machine.ReadWord(description + 0xC), machine.ReadWord(description + 0xE),
                  static_cast<int>((corner >> 16) & 0xFF), static_cast<int>(corner >> 24)
                };
                sprite.colour = machine.ReadDword(description + 8);
                recording.sprites.push_back(sprite);
                run.sprites.push_back(placed());
            }
            return machine.GetArgument(3);
        });
        // Instead of putting a point on the screen, keep where the camera sees it.
        const auto project = [&](uint32_t vector, uint32_t corner){
            const uint32_t unit = machine.ReadDword(MATRIX_UNIT);
            for (unsigned int row = 0; row < 3; row ++){
                double value = static_cast<int32_t>(machine.ReadDword(unit + UNIT_TRANSLATION + 4 * row));
                for (unsigned int column = 0; column < 3; column ++){
                    value += Signed(machine.ReadWord(unit + UNIT_ROTATION + 6 * row + 2 * column))
                      * Signed(machine.ReadWord(vector + 2 * column)) / 4096.0;
                }
                machine.WriteFloat(CORNERS[corner] + 4 * row, static_cast<float>(value));
            }
            machine.WriteFloat(CORNERS[corner] + 12, 1.0f);
        };
        const auto projection = [&](std::initializer_list<unsigned int> corners){
            const std::vector<unsigned int> list(corners);
            return [&, list](){
                for (unsigned int i = 0; i < list.size(); i ++) project(machine.GetArgument(i), list[i]);
                // Some effects use the depth: any in front of the camera is good.
                machine.WriteDword(DEPTH, PROJECTED_DEPTH);
                return PROJECTED_DEPTH;
            };
        };
        machine.Replace(PROJECT_FIRST, projection({0}));
        machine.Replace(PROJECT_SECOND, projection({1}));
        machine.Replace(PROJECT_FOURTH, projection({3}));
        machine.Replace(PROJECT_THREE, projection({0, 1, 2}));
        machine.Replace(PROJECT_FOUR, projection({0, 1, 2, 3}));
        // The textures given to the materials.
        std::array<int, MATERIALS> materials;
        materials.fill(-1);
        machine.Replace(SET_MATERIAL, [&](){
            const uint32_t material = machine.GetArgument(1);
            const uint32_t value = machine.GetArgument(2);
            if (material < MATERIALS && value >= TEXTURES && value < TEXTURES + MAX_FILES * FILE_SIZE)
                materials[material] = FileIndex(value, TEXTURES, recording);
            return 0u;
        });
        machine.Replace(SUBMIT_POLYGON, [&](){
            // The packet of the original hardware: the code is at 7.
            const uint32_t packet = machine.GetArgument(0);
            const uint8_t code = machine.ReadByte(packet + 7);
            const bool polygon_code = (code & 0xE0) == 0x20;
            // Lines between 2 points, or 3 or 4 in a row.
            const bool line = (code & 0xE0) == 0x40;
            const bool dot = (code & 0xFC) == 0x68;
            // Rectangles on the screen, with or without texture, aren't recorded.
            if ((code & 0xF8) == 0x60){
                recording.left_out ++;
                return 0u;
            }
            if (line && machine.ReadDword(SCREEN_POLYGONS) != 0){
                recording.left_out ++;
                return 0u;
            }
            if (!polygon_code && !dot && !line) throw std::runtime_error("The effect draws an unsupported shape.");
            const bool gradient = (polygon_code || line) && (code & 0x10) != 0;
            const bool textured = polygon_code && (code & 0x04) != 0;
            const int blend = (code & 0x02) ? static_cast<int>(machine.ReadDword(POLYGON_BLEND) & 3) : -1;
            const bool on_screen = machine.ReadDword(SCREEN_POLYGONS) != 0;
            const bool corner_depths = machine.ReadDword(DEPTH_PER_CORNER) != 0;
            // Cleared to know if the next polygon is given its depths too.
            machine.WriteDword(DEPTH_PER_CORNER, 0);
            // Some effects project their points themselves and make polygons on the screen with them and their
            // depths, like beams. They are where the points are: the depths are the ones of the projection.
            bool projected = on_screen && corner_depths && polygon_code;
            for (unsigned int i = 0; projected && i < ((code & 0x08) ? 4u : 3u); i ++){
                projected = machine.ReadFloat(CORNER_DIVISORS[i]) == 1.0f
                  && machine.ReadFloat(CORNER_DEPTHS[i]) > CAMERA_DISTANCE / 2;
            }
            if (on_screen && !projected){
                // Polygons on the screen are only used to colour it: record the colour of their corners.
                std::array<unsigned int, 3> sum{};
                const unsigned int count = gradient ? ((code & 0x08) ? 4 : 3) : 1;
                bool uniform = true;
                for (unsigned int i = 0; i < count; i ++){
                    const uint32_t colour = machine.ReadDword(packet + 4 + (textured ? 12 : 8) * i) & 0xFFFFFF;
                    uniform = uniform && colour == (machine.ReadDword(packet + 4) & 0xFFFFFF);
                    for (unsigned int k = 0; k < 3; k ++) sum[k] += (colour >> (8 * k)) & 0xFF;
                }
                // The ones with a texture or that don't let see through hide the screen: they are left out.
                // The summons also draw shapes with several colours, like beams, that cover only a part of it.
                if (textured || blend < 0 || (summon && !uniform)){
                    recording.left_out ++;
                    return 0u;
                }
                recording.flashes.push_back({
                  tick, static_cast<uint8_t>(sum[0] / count), static_cast<uint8_t>(sum[1] / count),
                  static_cast<uint8_t>(sum[2] / count), static_cast<unsigned int>(blend)
                });
                return 0u;
            }
            Run::PlacedPolygon polygon{};
            polygon.data.tick = tick;
            const unsigned int line_points = (code & 0x08) ? ((code & 0x04) ? 4 : 3) : 2;
            polygon.data.corners = dot ? 1 : (line ? line_points : ((code & 0x08) ? 4 : 3));
            polygon.data.blend = blend;
            polygon.data.texture = -1;
            if (textured){
                const unsigned int material = blend < 0 ? OPAQUE_MATERIAL
                  : (blend == 0 ? AVERAGE_MATERIAL : ADDING_MATERIAL);
                polygon.data.texture = materials[material];
                // Without a file the texture is a copy of the screen, to distort it: not recorded.
                if (polygon.data.texture < 0){
                    recording.left_out ++;
                    return 0u;
                }
                polygon.data.clut = machine.ReadWord(packet + 0xE);
            }
            // Every corner has its position (4 bytes, unused), before it its colour in the polygons with a gradient
            // (the others have only one), and after it its place in the texture.
            const uint32_t stride = 4 + (gradient ? 4 : 0) + (textured ? 4 : 0);
            for (unsigned int i = 0; i < polygon.data.corners; i ++){
                const uint32_t colour = machine.ReadDword(packet + 4 + (gradient ? stride * i : 0));
                for (unsigned int k = 0; k < 3; k ++) polygon.data.colours[i][k] = (colour >> (8 * k)) & 0xFF;
                if (textured){
                    const uint32_t place = packet + 0xC + stride * i;
                    polygon.data.uv[i] = {machine.ReadByte(place), machine.ReadByte(place + 1)};
                }
                if (projected){
                    const uint32_t position = packet + 8 + stride * i;
                    polygon.corners[i] = {
                      Signed(machine.ReadWord(position)), Signed(machine.ReadWord(position + 2)),
                      static_cast<int>(std::lround(machine.ReadFloat(CORNER_DEPTHS[i])))
                    };
                }
                else{
                    for (unsigned int k = 0; k < 3; k ++)
                        polygon.corners[i][k] = static_cast<int>(std::lround(machine.ReadFloat(CORNERS[i] + 4 * k)));
                }
            }
            polygon.unit = placed();
            if (!line){
                run.polygons.push_back(polygon);
                return 0u;
            }
            // Lines are kept one by one.
            for (unsigned int i = 0; i + 1 < line_points; i ++){
                Run::PlacedPolygon segment = polygon;
                segment.data.corners = 2;
                for (unsigned int end = 0; end < 2; end ++){
                    segment.data.colours[end] = polygon.data.colours[i + end];
                    segment.corners[end] = polygon.corners[i + end];
                }
                run.polygons.push_back(segment);
            }
            return 0u;
        });
        for (uint32_t function : {RENDERER_MATRIX, RENDERER_ROTATION, RENDERER_PROJECTION})
            machine.Replace(function, [](){return 0u;});
        for (uint32_t function : {LOAD_SKY, DRAW_SKY, CREATE_SKY, DRAW_SKY_MODEL, DRAW_SKY_POLYGONS}) machine.Replace(function, [](){return 0u;});
        uint32_t heap = HEAP;
        machine.Replace(ALLOCATE, [&](){
            const uint64_t size = static_cast<uint64_t>(machine.GetArgument(0)) * machine.GetArgument(1);
            const uint32_t result = heap;
            if (size > X86Machine::SCRATCH + X86Machine::SCRATCH_SIZE - heap)
                throw std::runtime_error("The effect uses too much memory.");
            heap += static_cast<uint32_t>((size + 15) & ~15u);
            return result;
        });
        machine.Replace(RELEASE, [](){return 0u;});
        // There is no screen: the effects that ask get its corner.
        machine.Replace(PROJECT_ON_SCREEN, [&](){
            machine.WriteDword(machine.GetArgument(1), 0);
            return PROJECTED_DEPTH;
        });
        machine.Replace(PROJECTION_ERRORS, [&](){
            machine.WriteDword(machine.GetArgument(0), 0);
            return 0u;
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
        for (uint32_t function : {
          FREE_SOUND, CHANGE_MODEL_LOOK, CLEAR_SCREEN, LOAD_CAMERA, USE_CAMERA,
          PREPARE_RENDERER
        })
            machine.Replace(function, [](){return 0u;});
        // The sounds of the slots, loaded by the effect.
        std::vector<std::array<uint32_t, SLOT_SOUNDS>> slots;
        machine.Replace(LOAD_SOUNDS, [&](){
            const uint32_t table = machine.GetArgument(0);
            slots.clear();
            for (unsigned int i = 0; i < SOUND_SLOTS && machine.ReadDword(table + 4 * i) != 0; i ++){
                std::array<uint32_t, SLOT_SOUNDS> slot;
                for (unsigned int s = 0; s < SLOT_SOUNDS; s ++)
                    slot[s] = machine.ReadDword(machine.ReadDword(table + 4 * i) + 4 * s);
                slots.push_back(slot);
            }
            return 0u;
        });
        machine.Replace(SOUND, [&](){
            // The command, the place of the sound, and its number or the one of a slot.
            const uint32_t command = machine.GetArgument(0);
            const uint32_t value = machine.GetArgument(2);
            std::vector<uint32_t> numbers = {value};
            if (command >= FIRST_SLOT_COMMAND && command <= LAST_SLOT_COMMAND){
                numbers.clear();
                if (value < slots.size()) numbers.assign(slots[value].begin(), slots[value].end());
            }
            Recording::Sound sound{tick, {}};
            // The game numbers the sounds from 1 (0 is none), the installed ones are named from 0.
            for (uint32_t number : numbers)
                if (number > 0 && number <= SOUND_COUNT) sound.ids.push_back(number - 1);
            if (!sound.ids.empty()) recording.sounds.push_back(sound);
            return 0u;
        });

        // What the engine is told to do with the creature of a summon, or of the skill that shows one.
        bool creature_shown = false, creature_new = false, knight_new = false;
        const bool has_creature = summon || (kind == Kind::ENEMY_SKILL && effect == CHOCOBUCKLE);
        if (has_creature){
            machine.Replace(BATTLE_COMMAND, [&](){
                const uint32_t command = machine.GetArgument(0);
                if (command == SHOW_CREATURE) creature_shown = creature_new = true;
                if (command == REMOVE_CREATURE) creature_shown = false;
                if (command == SHOW_KNIGHT) knight_new = true;
                return COMMAND_DATA + 0x40 * (command & 0xF);
            });
        }
        if (summon){
            // A bone of the creature, as the camera sees it: not turned, and very high.
            machine.Replace(GET_BONE, [&](){
                const uint32_t actor = machine.GetArgument(0);
                const uint32_t bone = machine.GetArgument(1);
                // The bones of other actors, and the numbers that aren't of bones, are at the origin of the scene.
                const bool known = actor == CREATURE && bone < MAX_BONE_NUMBER;
                size_t slot = std::find(run.bones.begin(), run.bones.end(), bone) - run.bones.begin();
                if (known && slot == run.bones.size()){
                    if (slot >= BONE_COUNT) throw std::runtime_error("The effect uses too many bones.");
                    run.bones.push_back(bone);
                }
                const uint32_t result = machine.GetArgument(2);
                for (unsigned int i = 0; i < 9; i ++)
                    machine.WriteWord(result + 2 * i, machine.ReadWord(CAMERA_MATRIX + 2 * i));
                for (unsigned int i = 0; i < 3; i ++){
                    uint32_t value = machine.ReadDword(CAMERA_MATRIX + 0x12 + 4 * i);
                    // The cameras don't turn the vertical axis.
                    if (i == 1 && known)
                        value -= BONE_MARK + BONE_STEP * static_cast<uint32_t>(slot) + (shifted ? CREATURE_SHIFT : 0);
                    machine.WriteDword(result + 0x12 + 4 * i, value);
                }
                return 0u;
            });
        }

        for (unsigned int i = 0; i < ACTOR_COUNT; i ++){
            const uint32_t actor = ACTORS + i * ACTOR_SIZE;
            machine.WriteWord(actor + ACTOR_SCALE, 4096);
            machine.WriteWord(actor + ACTOR_POINTS, point_count);
            machine.WriteWord(actor + ACTOR_EXTENT, static_cast<uint16_t>(extent));
            machine.WriteWord(actor + ACTOR_POSITION, static_cast<uint16_t>(shifted ? TARGET_SHIFT : 0));
            // The enemy skills go where the targets are, so those are also moved along z. The summons tell what
            // follows their creature by it not moving.
            const bool moved_along = shifted && CanBeDirected(kind);
            machine.WriteWord(actor + ACTOR_POSITION + 4, static_cast<uint16_t>(moved_along ? TARGET_SHIFT : 0));
            if (directed && i == CASTER) machine.WriteWord(actor + ACTOR_POSITION + 4, static_cast<uint16_t>(CasterDistance(kind)));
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
        // The matrices of the actors are seen by the camera, like the ones of the original. The caster and the
        // target of the directed effects face each other: the models face -z, and the target is turned half a turn.
        for (uint32_t actor : {CASTER, TARGET}){
            if (!directed) break;
            const uint32_t matrix = ACTOR_MATRICES + actor * ACTOR_MATRIX_SIZE;
            const int turn = actor == TARGET ? -1 : 1;
            const int distance = actor == CASTER ? CasterDistance(kind) : 0;
            for (unsigned int row = 0; row < 3; row ++){
                // The root of the caster is as high as its points (the cameras don't turn the vertical axis).
                int position = row == 2 ? CAMERA_DISTANCE : (row == 1 && actor == CASTER ? -CASTER_HEIGHT : 0);
                for (unsigned int column = 0; column < 3; column ++){
                    const int camera = turned ? TURNED_CAMERA[3 * row + column] : (row == column ? 4096 : 0);
                    // Only x and z change with the half turn.
                    const int value = column == 1 ? camera : camera * turn;
                    machine.WriteWord(matrix + 6 * row + 2 * column, static_cast<uint16_t>(value));
                    if (column == 2) position += camera / 4096 * distance;
                }
                machine.WriteDword(matrix + 0x12 + 4 * row, static_cast<uint32_t>(position));
            }
        }
        // The target is an enemy, that faces the party: some effects send things the way it faces.
        if (!summon) machine.WriteWord(ACTORS + TARGET * ACTOR_SIZE + ACTOR_YAW, FACING_TARGETS);
        // Only for the summons: some spells read where the camera is.
        for (unsigned int i = 0; summon && i < 3; i ++){
            machine.WriteWord(SUMMON_CAMERA_POSITION + 2 * i, NO_CAMERA);
            machine.WriteWord(SUMMON_CAMERA_LOOK + 2 * i, NO_CAMERA);
        }
        machine.WriteDword(RUNNING_FLAG, 1);
        machine.WriteDword(GAME_OBJECT, X86Machine::SCRATCH);
        machine.WriteWord(PROJECTION_DISTANCE, DEFAULT_PROJECTION_DISTANCE);
        // The hits of Tifa's limits are numbered by themselves, and belong to the same effect.
        const unsigned int number = kind == Kind::LIMIT_HIT ? TIFA_LIMIT_EFFECT : effect;
        // Some effects share a function that picks them by the action (0x5C13F4).
        machine.WriteByte(ACTORS + CASTER * ACTOR_SIZE + ACTOR_EFFECT, static_cast<uint8_t>(number));
        machine.WriteByte(
          ACTORS + CASTER * ACTOR_SIZE + ACTOR_COMMAND,
          kind == Kind::ENEMY_SKILL ? ENEMY_SKILL_COMMAND
          : kind == Kind::ENEMY_ATTACK ? ENEMY_ATTACK_COMMAND
          : IsLimit(kind) ? LIMIT_COMMAND : MAGIC_COMMAND
        );
        machine.WriteByte(ACTING, CASTER);
        machine.WriteWord(TARGETS, 1u << TARGET);
        // Roulette picks one of the actors that can be hit (the battle's mask of the ones that are alive, and the
        // one of those left out): the only one there is.
        machine.WriteWord(HITTABLE_ACTORS, static_cast<uint16_t>(1u << TARGET));
        // Some effects keep their state in tables that the battle makes: they are empty ones here.
        machine.WriteDword(0xBF7698, X86Machine::SCRATCH + 0x4000);
        machine.WriteDword(0x9E4FCC, X86Machine::SCRATCH + 0x5000);
        // Super Nova (143) waits until the members of the party don't face the same way.
        if (kind == Kind::ENEMY_ATTACK && effect == SUPER_NOVA){
            machine.WriteWord(0xBE386E, 0);
            machine.WriteWord(0xBE38A2, 0x400);
            machine.WriteWord(0xBE38D6, 0x800);
        }
        machine.WriteWord(EXCLUDED_ACTORS, 0);
        // The impacts have no function of their own.
        const uint32_t function = summon ? SummonFunction(exe, effect)
          : kind == Kind::IMPACT ? 0
          : TableFunction(exe, kind, number);
        // Everything above gives the effect its number: from here, reading it is noted.
        machine.Watch(ACTORS + CASTER * ACTOR_SIZE + ACTOR_EFFECT);
        if (kind == Kind::IMPACT) machine.Call(SHOW_IMPACT, {TARGET, effect});
        else machine.Call(function, {1u << TARGET, CASTER});
        if (kind == Kind::LIMIT_HIT) machine.Call(TIFA_HITS + TIFA_HIT_SIZE * effect, {1u << TARGET, CASTER});

        const bool impact_list = UsesImpactList(effect, kind);
        // The last tick in which something new was drawn or heard.
        size_t last_drawn = 0;
        unsigned int last_tick = 0;
        const auto running = [&](){
            for (unsigned int i = 0; i < MAIN_CALLBACK_COUNT; i ++)
                if (machine.ReadDword(MAIN_CALLBACKS + 4 * i) != 0) return true;
            for (unsigned int i = 0; i < SECOND_CALLBACK_COUNT; i ++)
                if (machine.ReadDword(SECOND_CALLBACKS + 4 * i) != 0) return true;
            // Outside of the impacts, some callbacks of the third list never leave it.
            const size_t drawn = run.sprites.size() + run.models.size() + run.polygons.size()
              + run.recording.flashes.size() + run.recording.sounds.size() + run.recording.left_out;
            if (drawn != last_drawn){
                last_drawn = drawn;
                last_tick = tick;
            }
            const bool wait = impact_list && (kind == Kind::IMPACT || tick - last_tick < IMPACT_IDLE_TICKS);
            for (unsigned int i = 0; wait && i < IMPACT_CALLBACK_COUNT; i ++)
                if (machine.ReadDword(IMPACT_CALLBACKS + 4 * i) != 0) return true;
            return false;
        };
        for (; running(); tick ++){
            if (tick >= MAX_TICKS) throw std::runtime_error("The effect doesn't end.");
            machine.Call(RUN_MAIN);
            machine.Call(RUN_SECOND);
            if (impact_list) machine.Call(RUN_IMPACTS);
            // The projection distance of this tick, when it changes.
            const int projection = Signed(machine.ReadWord(PROJECTION_DISTANCE));
            const int last_projection = recording.projection.empty()
              ? DEFAULT_PROJECTION_DISTANCE : recording.projection.back().distance;
            if (projection != last_projection) recording.projection.push_back({tick, projection});
            if (!has_creature) continue;
            const uint32_t actor = ACTORS + CREATURE * ACTOR_SIZE;
            const auto vector = [&](uint32_t address){
                return std::array<int, 3>{
                  Signed(machine.ReadWord(address)), Signed(machine.ReadWord(address + 2)),
                  Signed(machine.ReadWord(address + 4))
                };
            };
            // The engine puts the creature where the command says, then the effect moves it.
            if (creature_new){
                const uint32_t position = COMMAND_DATA + 0x40 * SHOW_CREATURE + COMMAND_POSITION;
                for (unsigned int i = 0; i < 3; i ++)
                    machine.WriteWord(actor + ACTOR_POSITION + 2 * i, machine.ReadWord(position + 2 * i));
                machine.WriteWord(
                  actor + ACTOR_YAW, machine.ReadWord(COMMAND_DATA + 0x40 * SHOW_CREATURE + COMMAND_VALUE)
                );
                creature_new = false;
            }
            if (knight_new){
                const unsigned int number = machine.ReadWord(COMMAND_DATA + 0x40 * SHOW_KNIGHT + COMMAND_VALUE);
                if (number < KNIGHT_COUNT) recording.knights.push_back({tick, number});
                knight_new = false;
            }
            if (creature_shown){
                recording.creature.push_back(
                  {
                    tick, vector(actor + ACTOR_POSITION),
                    Signed(machine.ReadWord(actor + ACTOR_YAW)) - FACING_TARGETS
                  }
                );
            }
            if (!summon) continue;
            Recording::Camera camera{
              tick, vector(SUMMON_CAMERA_POSITION), vector(SUMMON_CAMERA_LOOK), false, false
            };
            if (camera.position[0] != NO_CAMERA && camera.look[0] != NO_CAMERA){
                recording.camera.push_back(camera);
            }
        }
        recording.ticks = tick;
        recording.reads_number = machine.WasRead();
        return run;
    }

    /**
     * Where something is in the scene, how far it was moved along the view, and its matrix.
     */
    struct Solved{
        std::array<int, 3> position;
        int depth;
        /** Movement to the right of the view. Only the impacts have it. */
        int side;
        std::array<int, 9> matrix;
        bool facing;
        /** The position is the one the cameras see: it's placed from them. */
        bool view;
    };

    /** True if something both cameras see in the same place is placed from them. */
    bool InView(int32_t depth){
        return depth >= VIEW_NEAR && depth < CAMERA_DISTANCE / 2;
    }

    /**
     * Thrown for what is drawn on the screen, wherever the camera is.
     */
    struct OnScreen{};

    /**
     * Thrown for what is somewhere that depends on the camera in other ways.
     */
    struct Unplaced : std::runtime_error{
        Unplaced(): std::runtime_error("The effect draws things in an unsupported place."){}
    };

    /**
     * Gets where a translation of the matrix unit is in the scene, from the runs with both cameras.
     */
    Solved SolvePosition(const Run::Placed& straight, const Run::Placed& turned, bool sideways, bool on_screen){
        if (sideways){
            // The straight camera sees x + side and z + depth, and the turned one -z + side and x + depth.
            const int first = straight.translation[0] - (turned.translation[2] - CAMERA_DISTANCE);
            const int second = straight.translation[2] - CAMERA_DISTANCE + turned.translation[0];
            const int side = (first + second) / 2;
            const int depth = (second - first) / 2;
            if (std::abs(straight.translation[1] - turned.translation[1]) > 2) throw Unplaced();
            return {
              {straight.translation[0] - side, straight.translation[1],
               straight.translation[2] - CAMERA_DISTANCE - depth},
              depth, side, straight.matrix, true, false
            };
        }
        // The turned camera sees the z of the scene as -x, so both positions give it and the movement along the view.
        const int z = -turned.translation[0];
        const int depth = straight.translation[2] - CAMERA_DISTANCE - z;
        const int other = turned.translation[2] - CAMERA_DISTANCE - straight.translation[0];
        if (std::abs(depth - other) > 16 || std::abs(depth) > 0x8000
          || std::abs(straight.translation[1] - turned.translation[1]) > 2){
            // What both cameras see in the same place is fixed to the view.
            if (straight.translation != turned.translation) throw Unplaced();
            if (!on_screen) throw OnScreen();
            // Beside the target: moved to the right of the view from it.
            if (std::abs(straight.translation[2] - CAMERA_DISTANCE) < BESIDE_DEPTH)
                return SolvePosition(straight, turned, true, false);
            if (!InView(straight.translation[2])) throw OnScreen();
            return {straight.translation, 0, 0, straight.matrix, true, true};
        }
        Solved result{{straight.translation[0], straight.translation[1], z}, depth, 0, straight.matrix, true, false};
        return result;
    }

    /**
     * Takes the camera out of what was drawn, from the runs with both cameras.
     */
    Solved Solve(
      const Run::Placed& straight, const Run::Placed& turned, unsigned int* guessed, bool sideways, bool on_screen
    ){
        Solved result = SolvePosition(straight, turned, sideways, on_screen);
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
        if (!same && !follows){
            if (guessed == nullptr) throw std::runtime_error("The effect turns things in an unsupported way.");
            // The summons turn some things in other ways: as the first camera sees them, they face it.
            (*guessed) ++;
        }
        // What is placed from the camera is turned from it too.
        result.facing = result.view || same || !follows;
        return result;
    }

    /**
     * A polygon without the camera.
     */
    struct SolvedPolygon{
        /** Its corners, in the scene, or from the place if facing. */
        std::array<std::array<int, 3>, 4> corners;
        /** The place of the facing ones. */
        Solved place;
        bool facing;
    };

    /**
     * Takes the camera out of a polygon, from the runs with both cameras.
     */
    SolvedPolygon SolveCorners(
      const Run::PlacedPolygon& straight, const Run::PlacedPolygon& turned, unsigned int* guessed, bool on_screen
    ){
        SolvedPolygon polygon{};
        // The ones fixed to the view: both cameras see the same corners, near them.
        bool view = on_screen && straight.unit.translation == turned.unit.translation;
        for (unsigned int i = 0; view && i < straight.data.corners; i ++)
            view = straight.corners[i] == turned.corners[i] && InView(straight.corners[i][2]);
        if (view){
            polygon.facing = true;
            polygon.place.view = true;
            for (unsigned int i = 0; i < straight.data.corners; i ++) polygon.corners[i] = straight.corners[i];
            return polygon;
        }
        // It stays in the scene if the turned camera sees the same corners turned.
        bool stays = true, faces = true;
        for (unsigned int i = 0; i < straight.data.corners; i ++){
            const std::array<int, 3>& seen = straight.corners[i];
            polygon.corners[i] = {seen[0], seen[1], seen[2] - CAMERA_DISTANCE};
            for (unsigned int row = 0; row < 3; row ++){
                int expected = row == 2 ? CAMERA_DISTANCE : 0;
                for (unsigned int column = 0; column < 3; column ++)
                    expected += TURNED_CAMERA[3 * row + column] / 4096 * polygon.corners[i][column];
                stays = stays && std::abs(expected - turned.corners[i][row]) <= 4;
                // It faces the camera if both see the corners in the same places around the matrix unit.
                faces = faces && std::abs(
                  (seen[row] - straight.unit.translation[row])
                  - (turned.corners[i][row] - turned.unit.translation[row])
                ) <= 4;
            }
        }
        if (stays) return polygon;
        if (!faces){
            if (guessed == nullptr)
                throw std::runtime_error("The effect draws polygons that turn in an unsupported way.");
            (*guessed) ++;
        }
        polygon.facing = true;
        // Polygons have no movement to the side: the ones beside the target are left out.
        polygon.place = SolvePosition(straight.unit, turned.unit, false, false);
        for (unsigned int i = 0; i < straight.data.corners; i ++)
            for (unsigned int k = 0; k < 3; k ++)
                polygon.corners[i][k] = straight.corners[i][k] - straight.unit.translation[k];
        return polygon;
    }

    /**
     * Thrown when a place can't be said from the target.
     */
    struct Unfit{};

    /**
     * A number from its values with the two sizes of the target.
     */
    Recording::Value Fit(int first, int second){
        const double slope = static_cast<double>(second - first) / (SECOND_EXTENT - FIRST_EXTENT);
        return {first - slope * FIRST_EXTENT, slope};
    }

    /**
     * Gets where the source of a point asked by an effect is.
     */
    Recording::Place::Source PointSource(unsigned int point){
        if (point >= FIRST_MODEL_POINT_NUMBER && point < FIRST_MODEL_POINT_NUMBER + MODEL_POINT_COUNT)
            return {Recording::Place::Anchor::MODEL_POINT, point - FIRST_MODEL_POINT_NUMBER};
        return {Recording::Place::Anchor::POINT, point};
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
        Recording::Place place{};
        place.height_weight = 1;
        for (unsigned int i = 0; i < 3; i ++) place.offset[i] = Fit(first[i], second[i]);
        // The number from 1 of the point moved a distance, 0 if there is none.
        const auto point_moved = [&](int moved) -> unsigned int{
            const int number = (moved + POINT_SHIFT / 2) / POINT_SHIFT;
            if (number <= 0 || std::abs(moved - number * POINT_SHIFT) > 8 || static_cast<size_t>(number) > points.size())
                return 0;
            return number;
        };
        const auto source = [&](unsigned int number){return PointSource(points[number - 1]);};
        const auto unsupported = [](){throw Unfit();};

        // On the ground, both coordinates must follow the same thing.
        const int x = shifted[0] - first[0], z = shifted[2] - first[2];
        if (std::abs(x - z) > 8) unsupported();
        if (std::abs(x - TARGET_SHIFT) > 8){
            const unsigned int number = point_moved(x);
            if (number == 0) unsupported();
            place.ground = source(number);
        }

        // The height is the one of the ground, of a point, or between both.
        const int y = shifted[1] - first[1];
        if (std::abs(y) <= 8) return place;
        const unsigned int number = point_moved(y);
        if (number != 0) place.height = source(number);
        else if (points.size() == 1 && y > 0 && y < POINT_SHIFT){
            place.height = source(1);
            place.height_weight = static_cast<double>(y) / POINT_SHIFT;
        }
        else unsupported();
        // Where a point is isn't part of the offset: the first runs have it at the size of the target over the ground.
        place.offset[1].per_extent += place.height_weight;
        return place;
    }
}

EffectRecorder::EffectRecorder(const ExeImage& exe, FileReader files): exe_(exe), files_(std::move(files)){
    // All the functions used must start where they do in the supported executable (push ebp; mov ebp, esp).
    for (uint32_t function : {
      RESET, RUN_MAIN, RUN_SECOND, RUN_IMPACTS, SHOW_IMPACT, BUILD_PATH, LOAD_FILES, GET_MODEL, GET_TEXTURE, GET_ANIMATION, GET_MODEL_POINT,
      DRAW_SPRITE, DRAW_MODEL, DRAW_SQUARE, GET_SHARED_TEXTURE, SUBMIT_POLYGON, PROJECT_THREE, ADD_SCREEN_COLOUR, SUBTRACT_SCREEN_COLOUR, HIT, SOUND
    }){
        if ((exe.ReadDword(function) & 0xFFFFFF) != 0xEC8B55)
            throw std::runtime_error("Unsupported version of ff7.exe.");
    }
    if (exe.ReadDword(MAGIC_TABLE + 4 * 27) != 0x5B9810) throw std::runtime_error("Unsupported version of ff7.exe.");
}

const std::vector<unsigned int>& EffectRecorder::GetSupportedEffects(){
    // Not here: Escape (25), which only draws the screen itself, and Remove (26), which reads the pixels of its
    // textures from the graphics driver.
    static const std::vector<unsigned int> effects = {
      // Cure, Cure2, Cure3, Regen, Poisona, Esuna, Resist.
      0, 1, 2, 3, 4, 5, 6,
      // Life, Life2, Mini, Toad, Sleepel, Confu.
      7, 8, 9, 10, 11, 12,
      // Silence, Berserk, Barrier, MBarrier, Reflect, Wall, Haste, Slow, Stop, DeBarrier, DeSpell, Death.
      13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24,
      // Fire, Fire2, Fire3, Ice, Ice2, Ice3, Bolt, Bolt2, Bolt3.
      27, 28, 29, 30, 31, 32, 33, 34, 35,
      // Quake, Quake2, Quake3, Bio, Bio2, Bio3, Demi, Demi2, Demi3.
      36, 37, 38, 39, 40, 41, 42, 43, 44,
      // Comet, Comet2, Freeze, Break, Tornado, Flare, FullCure, Ultima, Shield.
      45, 46, 47, 48, 49, 50, 51, 52, 53
    };
    return effects;
}

const std::vector<unsigned int>& EffectRecorder::GetSupportedImpacts(){
    static const std::vector<unsigned int> impacts = [](){
        std::vector<unsigned int> all(IMPACT_COUNT);
        std::iota(all.begin(), all.end(), 0u);
        return all;
    }();
    return impacts;
}

Recording EffectRecorder::RecordImpact(unsigned int impact) const{
    if (impact >= IMPACT_COUNT) throw std::runtime_error("There is no impact " + std::to_string(impact) + ".");
    return Record(impact, Kind::IMPACT);
}

const std::vector<unsigned int>& EffectRecorder::GetSupportedSummons(){
    // The 16 summons, in the order of their materia (Odin is the one of Zantetsuken), then the Fat Chocobo
    // that Choco/Mog can call and the Odin of Gungnir.
    static const std::vector<unsigned int> summons = {
      0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17
    };
    return summons;
}

Recording EffectRecorder::RecordMagic(unsigned int effect) const{
    const std::vector<unsigned int>& supported = GetSupportedEffects();
    if (std::find(supported.begin(), supported.end(), effect) == supported.end())
        throw std::runtime_error("Magic effect " + std::to_string(effect) + " can't be recorded yet.");
    return Record(effect, Kind::MAGIC);
}

const std::vector<unsigned int>& EffectRecorder::GetSupportedEnemySkills(){
    static const std::vector<unsigned int> skills = {
      // Frog Song, L4 Suicide, Magic Hammer, White Wind, Big Guard, Angel Whisper, Dragon Force, Death Force.
      0, 1, 2, 3, 4, 5, 6, 7,
      // Flame Thrower, Laser, Matra Magic, Bad Breath, Beta, Aqualung, Trine, Magic Breath.
      8, 9, 10, 11, 12, 13, 14, 15,
      // ????, Goblin Punch, Chocobuckle, L5 Death, Death Sentence, Roulette, Shadow Flare, Pandora's Box.
      16, 17, 18, 19, 20, 21, 22, 23
    };
    return skills;
}

Recording EffectRecorder::RecordEnemySkill(unsigned int effect) const{
    const std::vector<unsigned int>& supported = GetSupportedEnemySkills();
    if (std::find(supported.begin(), supported.end(), effect) == supported.end())
        throw std::runtime_error("Enemy skill " + std::to_string(effect) + " can't be recorded yet.");
    return Record(effect, Kind::ENEMY_SKILL);
}

const std::vector<unsigned int>& EffectRecorder::GetSupportedEnemyAttacks(){
    // Not here: 52, which reads the pixels of its textures, 119, which draws nothing that is recorded, 143, 150 and
    // 151, which draw a sky, and 157, which has no function.
    static const std::vector<unsigned int> attacks = [](){
        std::vector<unsigned int> all;
        for (unsigned int i = 0; i < ENEMY_ATTACK_COUNT; i ++){
            if (i == 52 || i == 119 || i == 143 || i == 150 || i == 151 || i == 157) continue;
            all.push_back(i);
        }
        return all;
    }();
    return attacks;
}

Recording EffectRecorder::RecordEnemyAttack(unsigned int effect) const{
    const std::vector<unsigned int>& supported = GetSupportedEnemyAttacks();
    if (std::find(supported.begin(), supported.end(), effect) == supported.end())
        throw std::runtime_error("Enemy attack effect " + std::to_string(effect) + " can't be recorded yet.");
    return Record(effect, Kind::ENEMY_ATTACK);
}

const std::vector<unsigned int>& EffectRecorder::GetSupportedLimits(){
    // Not here: Tifa's (21), whose function only loads the files (see GetSupportedLimitHits), 56, which draws
    // nothing that is recorded, Ungarmax (12), 77 and 78, which don't end, Satellite Beam (11), which fails, and
    // 22 to 27 and 43 to 48, which have no function.
    static const std::vector<unsigned int> limits = {
      // Cloud, Barret.
      0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 13,
      // Aerith.
      14, 15, 16, 17, 18, 19, 20,
      // Cid, Red XIII, Cait Sith's Dice.
      28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42,
      // Yuffie.
      49, 50, 51, 52, 53, 54, 55,
      // The ones of the Cait Sith's slots and Vincent's transformations, and others.
      57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 79
    };
    return limits;
}

Recording EffectRecorder::RecordLimit(unsigned int effect) const{
    const std::vector<unsigned int>& supported = GetSupportedLimits();
    if (std::find(supported.begin(), supported.end(), effect) == supported.end())
        throw std::runtime_error("Limit effect " + std::to_string(effect) + " can't be recorded yet.");
    return Record(effect, Kind::LIMIT);
}

const std::vector<unsigned int>& EffectRecorder::GetSupportedLimitHits(){
    static const std::vector<unsigned int> hits = [](){
        std::vector<unsigned int> all(TIFA_HIT_COUNT);
        for (unsigned int i = 0; i < TIFA_HIT_COUNT; i ++) all[i] = i;
        return all;
    }();
    return hits;
}

Recording EffectRecorder::RecordLimitHit(unsigned int hit) const{
    if (hit >= TIFA_HIT_COUNT) throw std::runtime_error("There is no limit hit " + std::to_string(hit) + ".");
    return Record(hit, Kind::LIMIT_HIT);
}

Recording EffectRecorder::RecordSummon(unsigned int effect) const{
    const std::vector<unsigned int>& supported = GetSupportedSummons();
    if (std::find(supported.begin(), supported.end(), effect) == supported.end())
        throw std::runtime_error("Summon effect " + std::to_string(effect) + " can't be recorded yet.");
    return Record(effect, Kind::SUMMON);
}

std::string EffectRecorder::GetRoutine(unsigned int effect, EffectKind kind) const{
    // The summons and Tifa's hits use their number in more ways, and the impacts have no routine of their own.
    if (kind == Kind::SUMMON || kind == Kind::IMPACT || kind == Kind::LIMIT_HIT) return "";
    // All that the number changes in the recording, apart from what the effect does when it reads it.
    return std::to_string(static_cast<int>(kind)) + ":" + std::to_string(TableFunction(exe_, kind, effect))
      + (UsesImpactList(effect, kind) ? ":impacts" : "")
      + (kind == Kind::ENEMY_SKILL && effect == CHOCOBUCKLE ? ":creature" : "");
}

Recording EffectRecorder::Record(unsigned int effect, Kind kind) const{
    bool too_many_points = false;
    try{
        return Record(effect, kind, FAKE_POINTS, too_many_points);
    }
    catch (const std::runtime_error&){
        if (!too_many_points) throw;
    }
    return Record(effect, kind, FEW_POINTS, too_many_points);
}

Recording EffectRecorder::Record(
  unsigned int effect, Kind kind, uint16_t point_count, bool& too_many_points
) const{

    // The effect runs with two sizes of the target, and with the target and its points moved, to know what
    // depends on each thing. All of it with two cameras, to take the camera out.
    std::vector<Run> runs;
    bool directed = false;
    bool reads_number = false;
    for (unsigned int i = 0; i < 6; i ++){
        runs.push_back(RunEffect(
          exe_, files_, effect, kind, i / 2 == 1 ? SECOND_EXTENT : FIRST_EXTENT, i / 2 == 2, i % 2 == 1, false,
          point_count, too_many_points
        ));
        reads_number = reads_number || runs.back().recording.reads_number;
        // The limits are done by the caster, and many read where it is without asking for its points.
        if (!runs.back().uses_caster && !IsLimit(kind)) continue;
        // What goes from the caster to the target is recorded as it is, with the caster away from it: there is
        // only one setup, with both cameras.
        directed = true;
        const Run straight = RunEffect(
          exe_, files_, effect, kind, FIRST_EXTENT, false, false, true, point_count, too_many_points
        );
        const Run turned = RunEffect(
          exe_, files_, effect, kind, FIRST_EXTENT, false, true, true, point_count, too_many_points
        );
        reads_number = reads_number || straight.recording.reads_number || turned.recording.reads_number;
        runs = {straight, turned, straight, turned, straight, turned};
        break;
    }
    // Summons and the skills from the caster are placed in the scene, and not from the target.
    const bool summon = kind == Kind::SUMMON || directed;
    const Run& first = runs[0];
    // If the effect doesn't draw the same things with other targets, only the first one tells where they are.
    bool comparable = true;
    for (const Run& run : runs){
        if (run.points != first.points || run.recording.ticks != first.recording.ticks
          || run.sprites.size() != first.sprites.size() || run.models.size() != first.models.size()
          || run.polygons.size() != first.polygons.size()){
            // With another camera it must be the same.
            if (&run == &runs[1])
                throw std::runtime_error("The effect changes with the camera in an unsupported way.");
            comparable = false;
        }
    }

    Recording recording = first.recording;
    recording.reads_number = reads_number;
    if (directed){
        recording.distance = CasterDistance(kind);
        if (first.caster_point >= 0){
            const Recording::Place::Source source = PointSource(static_cast<unsigned int>(first.caster_point));
            recording.caster_model_point = source.anchor == Recording::Place::Anchor::MODEL_POINT;
            recording.caster_point = static_cast<int>(source.index);
        }
    }
    // Where to count the things that are turned in ways that can only be guessed, if that's allowed.
    unsigned int* const guessed = summon ? &recording.approximate : nullptr;
    // The points of the cameras that follow the creature are the ones that moved with it.
    const std::vector<Recording::Camera>& moved = runs[4].recording.camera;
    for (size_t i = 0; i < recording.camera.size() && i < moved.size(); i ++){
        const auto follow = [](std::array<int, 3>& point, const std::array<int, 3>& other){
            if (point[1] - other[1] != CREATURE_SHIFT) return false;
            point[1] += FOLLOW_MARK;
            return true;
        };
        recording.camera[i].position_follows = follow(recording.camera[i].position, moved[i].position);
        recording.camera[i].look_follows = follow(recording.camera[i].look, moved[i].look);
    }
    // Where something is on a target of the first size: from its first point, or from the target.
    const auto typical_place = [&](const std::array<int, 3>& position){
        Recording::Place place{};
        place.height_weight = 1;
        std::array<int, 3> from{};
        if (!first.points.empty()){
            place.ground = PointSource(first.points[0]);
            place.height = place.ground;
            from = {0, -FIRST_EXTENT, 0};
        }
        for (unsigned int i = 0; i < 3; i ++) place.offset[i] = {static_cast<double>(position[i] - from[i]), 0};
        return place;
    };
    const auto constant = [](int value){return Recording::Value{static_cast<double>(value), 0};};
    // Where something of a summon is when it doesn't follow the target: in the scene, or from a bone of the
    // creature.
    const auto scene_place = [&](const std::array<int, 3>& position, bool from_bone){
        Recording::Place place{};
        place.height_weight = 1;
        place.ground = {Recording::Place::Anchor::SCENE, 0};
        std::array<int, 3> offset = position;
        if (from_bone && !first.bones.empty()){
            const int nearest = (-position[1] - BONE_MARK + BONE_STEP / 2) / BONE_STEP;
            const int slot = std::min(std::max(nearest, 0), static_cast<int>(first.bones.size()) - 1);
            place.ground = {Recording::Place::Anchor::CREATURE_BONE, first.bones[slot]};
            offset[1] += BONE_MARK + BONE_STEP * slot;
        }
        place.height = place.ground;
        for (unsigned int i = 0; i < 3; i ++) place.offset[i] = {static_cast<double>(offset[i]), 0};
        return place;
    };
    const auto still = [](const std::array<int, 3>& a, const std::array<int, 3>& b){
        return std::abs(a[0] - b[0]) <= 8 && std::abs(a[1] - b[1]) <= 8 && std::abs(a[2] - b[2]) <= 8;
    };
    // The place from the positions in the three setups of the target.
    const auto find_place = [&](
      const std::array<int, 3>& a, const std::array<int, 3>& b, const std::array<int, 3>& c
    ){
        if (summon && still(a, b)){
            if (still(a, c)) return scene_place(a, false);
            if (still({a[0], a[1] - CREATURE_SHIFT, a[2]}, c)) return scene_place(a, true);
        }
        return FitPlace(a, b, c, first.points);
    };

    // Where something placed from the camera is, from its positions with the two sizes of the target.
    const auto view_place = [](const std::array<int, 3>& first_size, const std::array<int, 3>& second_size){
        Recording::Place place{};
        place.height_weight = 1;
        place.ground = {Recording::Place::Anchor::VIEW, 0};
        place.height = place.ground;
        for (unsigned int i = 0; i < 3; i ++) place.offset[i] = Fit(first_size[i], second_size[i]);
        return place;
    };
    // The summons have their own camera: what is fixed to the screen in them is left out.
    const bool on_screen = kind != Kind::SUMMON;

    const auto fit = [&](Recording::Drawing& drawing, std::vector<Run::Placed> Run::* list, size_t i){
        const bool impact = kind == Kind::IMPACT;
        const Solved base = Solve((runs[0].*list)[i], (runs[1].*list)[i], guessed, impact, on_screen);
        // With the target moved, what is beside it has to be solved like the impacts to be seen as that.
        const bool sideways = impact || base.side != 0;
        drawing.facing = base.facing;
        try{
            if (!comparable) throw Unfit();
            std::array<Solved, 3> solved{base};
            for (unsigned int s = 1; s < 3; s ++){
                // The guesses are counted in the first run only.
                unsigned int ignored = 0;
                solved[s] = Solve(
                  // Only the place is taken from the run with the target moved, and some of what is beside it
                  // turns with where it is.
                  (runs[2 * s].*list)[i], (runs[2 * s + 1].*list)[i],
                  summon || (s == 2 && sideways && !impact) ? &ignored : nullptr, sideways, on_screen
                );
                if (solved[s].view != base.view) throw Unfit();
            }
            drawing.place = base.view ? view_place(solved[0].position, solved[1].position)
              : find_place(solved[0].position, solved[1].position, solved[2].position);
            drawing.depth = Fit(solved[0].depth, solved[1].depth);
            drawing.side = Fit(solved[0].side, solved[1].side);
            for (unsigned int m = 0; m < 9; m ++)
                drawing.matrix[m] = Fit(solved[0].matrix[m], solved[1].matrix[m]);
        }
        catch (const Unfit&){
            drawing.place = base.view ? view_place(base.position, base.position)
              : summon ? scene_place(base.position, false) : typical_place(base.position);
            drawing.depth = constant(base.depth);
            drawing.side = constant(base.side);
            for (unsigned int m = 0; m < 9; m ++) drawing.matrix[m] = constant(base.matrix[m]);
            recording.approximate ++;
        }
    };
    // What is fixed to the screen is left out.
    const auto fit_all = [&](auto& drawings, std::vector<Run::Placed> Run::* list){
        size_t kept = 0;
        for (size_t i = 0; i < drawings.size(); i ++){
            auto drawing = drawings[i];
            try{
                fit(drawing, list, i);
                drawings[kept ++] = drawing;
            }
            catch (const OnScreen&){recording.left_out ++;}
            // The summons have some that follow the camera.
            catch (const Unplaced&){
                if (!summon && kind != Kind::ENEMY_ATTACK) throw;
                recording.left_out ++;
            }
        }
        drawings.erase(drawings.begin() + kept, drawings.end());
    };
    fit_all(recording.sprites, &Run::sprites);
    fit_all(recording.models, &Run::models);
    for (size_t i = 0; i < first.polygons.size(); i ++){
        // What is somewhere that can't be said is left out of the summons.
        SolvedPolygon base;
        try{base = SolveCorners(runs[0].polygons[i], runs[1].polygons[i], guessed, on_screen);}
        catch (const OnScreen&){
            recording.left_out ++;
            continue;
        }
        catch (const Unplaced&){
            if (!summon && kind != Kind::ENEMY_ATTACK) throw;
            recording.left_out ++;
            continue;
        }
        Recording::Polygon polygon = first.polygons[i].data;
        polygon.facing = base.facing;
        const auto reference = [](const SolvedPolygon& solved){
            return solved.facing ? solved.place.position : solved.corners[0];
        };
        const auto corner = [](const SolvedPolygon& solved, unsigned int v, unsigned int c){
            return solved.corners[v][c] - (solved.facing ? 0 : solved.corners[0][c]);
        };
        try{
            if (!comparable) throw Unfit();
            std::array<SolvedPolygon, 3> solved{base};
            for (unsigned int n = 1; n < 3; n ++){
                unsigned int ignored = 0;
                solved[n] = SolveCorners(
                  runs[2 * n].polygons[i], runs[2 * n + 1].polygons[i], summon ? &ignored : nullptr, on_screen
                );
                if (solved[n].facing != polygon.facing || solved[n].place.view != base.place.view) throw Unfit();
            }
            // The corners of the ones fixed to the view are all their place.
            polygon.place = base.place.view ? view_place({0, 0, 0}, {0, 0, 0})
              : find_place(reference(solved[0]), reference(solved[1]), reference(solved[2]));
            if (polygon.facing) polygon.depth = Fit(solved[0].place.depth, solved[1].place.depth);
            for (unsigned int v = 0; v < polygon.corners; v ++){
                for (unsigned int c = 0; c < 3; c ++){
                    // The corners must move together.
                    if (std::abs(corner(solved[2], v, c) - corner(solved[0], v, c)) > 8) throw Unfit();
                    polygon.offsets[v][c] = Fit(corner(solved[0], v, c), corner(solved[1], v, c));
                }
            }
        }
        catch (const Unfit&){
            polygon.place = base.place.view ? view_place(reference(base), reference(base))
              : summon ? scene_place(reference(base), false) : typical_place(reference(base));
            if (polygon.facing) polygon.depth = constant(base.place.depth);
            for (unsigned int v = 0; v < polygon.corners; v ++)
                for (unsigned int c = 0; c < 3; c ++) polygon.offsets[v][c] = constant(corner(base, v, c));
            recording.approximate ++;
        }
        recording.polygons.push_back(polygon);
    }
    // The game needs to know when to apply the damage: at the end if the effect doesn't say.
    if (recording.hits.empty() && recording.ticks > 0) recording.hits.push_back(recording.ticks - 1);
    // Death Sentence only has its sound and the moment of the hit, and Roulette draws its pointer with rectangles of
    // the screen, which are left out: the game draws the pointer.
    const bool without_shapes = kind == Kind::ENEMY_SKILL && (effect == DEATH_SENTENCE || effect == ROULETTE);
    if (!without_shapes && recording.sprites.empty() && recording.models.empty() && recording.polygons.empty())
        throw std::runtime_error(
          "The effect didn't draw anything (" + std::to_string(recording.flashes.size()) + " flashes, "
          + std::to_string(recording.left_out) + " shapes left out, " + std::to_string(recording.ticks) + " ticks)."
        );
    return recording;
}
