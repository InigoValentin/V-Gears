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

#pragma once

#include <deque>
#include <map>
#include <string>
#include <vector>
#include <OgreVector3.h>

namespace Ogre{
    class Camera;
    class ManualObject;
}

namespace VGears {

    class WorldmapTerrain;

    /**
     * The particles of the world map, as ff7.exe moves and draws them (0x751D63 starts them, 0x75309D moves
     * them and 0x7522AD draws them): the splashes of the entities, the effects that follow them, and the wake
     * of the Midgar Zolom. They are sprites of the effect sheet of the game (dfx.tex).
     */
    class WorldmapParticles{

        public:

            /// Loads the tables that the installer takes from ff7.exe. Without them there are no particles.
            void Load();

            /// Removes everything.
            void Clear();

            /**
             * Moves the particles and the wake to their copies closest to a position, in a map that wraps
             * around.
             *
             * @param[in] terrain The terrain of the map.
             * @param[in] focus The position to be close to.
             */
            void Wrap(const WorldmapTerrain& terrain, const Ogre::Vector3& focus);

            /**
             * Starts an effect on an entity.
             *
             * @param[in] effect Number of the effect, as the scripts give it.
             * @param[in] position Position of the entity.
             * @param[in] heading Direction of the entity, in radians.
             * @param[in] flying True if the entity flies.
             * @param[in] from_front True if the position is the one of the front of the model, where the
             * beams come out.
             */
            void Spawn(
              const int effect, const Ogre::Vector3& position, const float heading, const bool flying,
              const bool from_front = false
            );

            /**
             * Repeats an effect on an entity, in one of the two slots.
             *
             * @param[in] slot 0 or 1.
             * @param[in] entity Name of the entity.
             * @param[in] effect Number of the effect.
             * @param[in] interval Frames between one and the next.
             */
            void StartTrail(const int slot, const std::string& entity, const int effect, const int interval);

            /// Stops the effect of a slot.
            void StopTrail(const int slot);

            /**
             * Adds a position of the wake of the Zolom, one for each frame of the game.
             *
             * @param[in] position Where it is.
             * @param[in] heading Where it goes, in radians.
             */
            void AddWake(const Ogre::Vector3& position, const float heading);

            /// Removes the wake.
            void ClearWake();

            /**
             * Moves the particles and draws them.
             *
             * @param[in] delta_time Seconds since the last time.
             * @param[in] camera Camera that looks at them.
             */
            void Update(const float delta_time, const Ogre::Camera* camera);

            /// Stops drawing them.
            void Hide();

            /**
             * Tells where the ground bends down, so the wake and the particles go down with it instead of floating
             * over the far ground.
             *
             * @param[in] start Where the ground starts to bend, as in {@see WorldmapBend::Set}.
             * @param[in] pixels_per_unit Pixels of the screen for a unit of x / depth, as in {@see WorldmapBend::Set}.
             */
            void SetBend(const float start, const float pixels_per_unit);

        private:
            float bend_start_ = 1.0e9f;
            float bend_pixels_ = 0.0f;


            struct Frame{
                /// Frames that it lasts, with the bit 7 set in the first one of a sequence.
                int duration;
                int mode;
                /// Half sizes, in units of 8 of the game.
                int width;
                int height;
                int u0, v0, u1, v1;
                int palette;
            };
            struct Type{
                int frame;
                bool flat;
            };
            struct Particle{
                Ogre::Vector3 position;
                Ogre::Vector3 velocity;
                float heading;
                float gravity;
                bool flat;
                int frame;
                int timer;
                int brightness;
                int width;
                int height;
                bool fading;
            };
            struct Trail{
                std::string entity;
                int effect = 0;
                int interval = 0;
                int counter = 0;
            };
            struct Wake{
                Ogre::Vector3 position;
                float heading;
            };

            /// Starts a particle.
            void Emit(
              const int type, const Ogre::Vector3& position, const float heading, const Ogre::Vector3& offset,
              const float velocity_heading, const Ogre::Vector3& velocity, const float gravity, const int size
            );

            /// A frame of the game.
            void Step();

            void Draw(const Ogre::Camera* camera);

            std::vector<Frame> frames_;
            std::vector<Type> types_;
            std::vector<Particle> particles_;
            Trail trails_[2];
            std::deque<Wake> wake_;
            float time_ = 0.0f;
            Ogre::ManualObject* object_ = nullptr;
    };
} // namespace VGears
