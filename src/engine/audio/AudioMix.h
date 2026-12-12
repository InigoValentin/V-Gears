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
 */

#pragma once

/**
 * The values of the sound operations of the original game (AKAO), as the engine takes them.
 */
namespace AudioMix{

    /**
     * Gets the gain of a volume of the original game.
     *
     * ff7.exe takes the volumes to decibels with a table (0x958d20). The gain is interpolated
     * between some of its values.
     *
     * @param[in] volume From 0 to 127.
     * @return From 0 to 1.
     */
    float Gain(const float volume);

    /**
     * Gets the pitch of a sound as ff7.exe changes it (0x73e5ba).
     *
     * @param[in] pitch From -128 (an octave down) to 127 (an octave up). 0 doesn't change it.
     * @return Factor of the frequency of the sound.
     */
    float Pitch(const float pitch);

    /**
     * Gets the side a sound comes from.
     *
     * @param[in] pan From 0 (left) to 127 (right), 64 is the center.
     * @return From -1 (left) to 1 (right).
     */
    float Pan(const float pan);

    /**
     * A value that goes to another one over some time.
     */
    class Ramp{

        public:

            /**
             * Constructor.
             *
             * @param[in] value Initial value.
             */
            explicit Ramp(const float value);

            /**
             * Starts to go to a value.
             *
             * @param[in] value Value to reach.
             * @param[in] seconds Time to reach it. With 0 it is reached at once.
             */
            void Set(const float value, const float seconds = 0.0f);

            /**
             * Advances the time.
             *
             * @param[in] delta Seconds.
             * @return True if the value changed.
             */
            bool Update(const float delta);

            /**
             * @return The current value.
             */
            float Get() const;

            /**
             * Tells if the value is still going towards its target.
             *
             * @return True while it moves.
             */
            bool IsMoving() const{return speed_ != 0.0f;}

        private:

            float value_;

            float target_;

            /**
             * Change of the value in a second, 0 if it isn't changing.
             */
            float speed_ = 0.0f;
    };
}
