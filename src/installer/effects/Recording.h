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

#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include "installer/effects/SpriteFile.h"

/**
 * What an effect does, tick by tick, on one target.
 *
 * Nothing in it depends on where the target is or on its size: places are given from points of the target, and
 * numbers that change with its size say how much.
 */
struct Recording{

    /**
     * A file loaded by the effect.
     */
    struct Resource{
        std::string folder;
        std::vector<std::string> files;
        /** Size given by the effect, models are scaled by it. */
        unsigned int scale;
    };

    /**
     * A number that depends on the size of the target: base + per_extent * size.
     */
    struct Value{
        double base;
        double per_extent;
    };

    /**
     * A place near the target, in units of the original game (y goes down).
     */
    struct Place{
        enum class Anchor{
            /** The position of the target. Its height is the one of the ground. */
            TARGET,
            /** The point index of the model of the target, modulo the number of points. */
            POINT,
            /** The point that the model of the target has at the position index of its list for the cameras. */
            MODEL_POINT,
            /** The origin of the battle scene, where the targets of a summon are. Only in summons. */
            SCENE,
            /** The bone index of the creature of a summon. Only in summons. */
            CREATURE_BONE,
            /** The camera: the offset is to the right, down and forward from it. */
            VIEW
        };
        struct Source{
            Anchor anchor;
            unsigned int index;
        };
        /** Where the position on the ground (x and z) comes from. */
        Source ground;
        /** Where the height (y) comes from. */
        Source height;
        /** Part of the height of that point used: 0.5 is halfway between the ground and the point. */
        double height_weight;
        /** From there. */
        std::array<Value, 3> offset;
    };

    /**
     * How something is drawn: where it is, and how it is turned and scaled.
     */
    struct Drawing{
        unsigned int tick;
        Place place;
        /** Movement along the view. Negative is toward the camera. */
        Value depth;
        /** Movement to the right of the view, in the impacts. */
        Value side;
        /** Rotation and scale, 3 by 3, by rows: 4096 is 1. */
        std::array<Value, 9> matrix;
        /**
         * True if the matrix is relative to the camera (x to the right, y down and z forward), false if it is
         * relative to the scene.
         */
        bool facing;
    };

    /**
     * A sprite drawn in a tick.
     */
    struct Sprite : Drawing{
        /** True if it's one quad given by the effect, with no sprite file. */
        bool square;
        /** The quad of a square. */
        SpriteFile::Quad quad;
        /** Index of the resource with the frames, if it isn't a square. */
        unsigned int animation;
        /** Index of the resource with the texture. */
        unsigned int texture;
        /** Resources with the textures of the pages of the sprite file, in order. Empty if the effect gives none. */
        std::vector<unsigned int> pages;
        /** Palette the effect asks for, -1 to use the ones of the sprite file. */
        int palette;
        /** Frame of the animation. */
        unsigned int frame;
        /** Colour and drawing code, as given to the drawing function. */
        uint32_t colour;
    };

    /**
     * A model drawn in a tick.
     */
    struct Model : Drawing{
        /** Index of the resource of the model. */
        unsigned int resource;
        /** Brightness, from 0 to 255 (full). */
        unsigned int brightness;
        /** Texture page: bit 0 chooses the texture, bits 5 and 6 how it is blended. */
        uint16_t page;
        /** Movement of the texture: u in the low byte, v in the high one. */
        uint16_t scroll;
        /** Palette the effect asks for, -1 to use the first one. */
        int palette;
    };

    /**
     * A dot, a line, a triangle or a square of one tick, made by the effect itself.
     */
    struct Polygon{
        unsigned int tick;
        /** The place the corners are given from. */
        Place place;
        /** True if the corners are relative to the camera, as the matrix of the drawings. */
        bool facing;
        /** Movement along the view of the facing ones. */
        Value depth;
        /** 1 (a dot of the size of a pixel), 2 (a line), 3 or 4. The squares are the triangles 0, 1, 2 and 1, 3, 2. */
        unsigned int corners;
        /** Index of the resource with the texture, -1 for none. */
        int texture;
        /** Palette of the texture, as given by the hardware: its row is in bits 6 to 15. */
        uint16_t clut;
        /** Place of every corner in the texture, in pixels. */
        std::array<std::array<uint8_t, 2>, 4> uv;
        /** The corners, from the place (if facing, from the place after the movement). */
        std::array<std::array<Value, 3>, 4> offsets;
        /** Red, green and blue of every corner. */
        std::array<std::array<uint8_t, 3>, 4> colours;
        /** -1 opaque. Else: 0 average, 1 add, 2 subtract, 3 add a quarter. */
        int blend;
    };

    /**
     * A colour put over the whole screen in a tick.
     */
    struct Flash{
        unsigned int tick;
        uint8_t red, green, blue;
        /** 1 adds the colour, 2 subtracts it. */
        unsigned int blend;
    };

    /**
     * Sounds that start in a tick.
     */
    struct Sound{
        unsigned int tick;
        /** Their numbers, as the installed sounds are named. */
        std::vector<unsigned int> ids;
    };

    /**
     * Where the creature of a summon is in a tick it's shown, in the scene.
     */
    struct Creature{
        unsigned int tick;
        std::array<int, 3> position;
        /** How much it's turned from facing the targets: 4096 is a whole turn. */
        int yaw;
    };

    /**
     * A knight of Knights of the Round, that appears in a tick.
     */
    struct Knight{
        unsigned int tick;
        /** From 0. */
        unsigned int number;
    };

    /**
     * The camera of a summon in a tick, in the scene.
     */
    struct Camera{
        unsigned int tick;
        /** Where it is, and the point it looks at. */
        std::array<int, 3> position, look;
        /**
         * True if they follow the creature: their heights are then from the root of its model.
         */
        bool position_follows, look_follows;
    };

    /**
     * Number of sprites, models and polygons whose places don't follow the target in a way that can be said: they
     * are as on a target of a common size.
     */
    unsigned int approximate = 0;
    /** Number of shapes drawn on the screen that aren't recorded. */
    unsigned int left_out = 0;

    /**
     * True if the effect read its own number. If it didn't, the others with the same routine (see
     * EffectRecorder::GetRoutine) have this same recording.
     */
    bool reads_number = false;
    /**
     * For the effects that go from the caster to the target, how far from it the caster is, along the z axis. Their
     * places are in the scene, with the target at its origin. 0 for the others.
     */
    unsigned int distance = 0;
    /**
     * For those, the first point of the model of the caster they ask, -1 if none: what is at the caster is there. A
     * point of the list of the model if {@see caster_model_point}, a number of point if not.
     */
    int caster_point = -1;
    bool caster_model_point = false;
    /** Number of ticks until the effect ends. */
    unsigned int ticks = 0;
    std::vector<Resource> resources;
    std::vector<Sprite> sprites;
    std::vector<Model> models;
    std::vector<Polygon> polygons;
    std::vector<Flash> flashes;
    /** Ticks when the effect hits the target. */
    std::vector<unsigned int> hits;
    std::vector<Sound> sounds;
    /** The ticks the creature of a summon is shown. */
    std::vector<Creature> creature;
    /** The knights, in the order they appear. */
    std::vector<Knight> knights;
    /** The ticks a summon moves the camera. */
    std::vector<Camera> camera;

    /**
     * A change of the projection distance of the battle (the H of the PlayStation, 512 when the battle starts).
     */
    struct Projection{
        unsigned int tick;
        int distance;
    };

    /** The ticks the effect changes the projection distance (summons zoom with it). */
    std::vector<Projection> projection;
};
