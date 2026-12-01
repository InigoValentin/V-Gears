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
 * A fade of the colour added to a model from a value to another one (the LIGHT operation of
 * KAWAI), as ff7.exe runs it (0x64eef0).
 */
class ColourFade{

    public:

        /**
         * Prepares a fade.
         *
         * @param[in] from Red, green and blue to start with.
         * @param[in] to Red, green and blue to reach.
         * @param[in] step Change of each of them in a frame. It is taken as negative if the
         * value to reach is.
         */
        void Set(const int (&from)[3], const int (&to)[3], const int (&step)[3]);

        /**
         * Runs a frame.
         *
         * @param[out] colour Red, green and blue to add to the model in this frame.
         * @return True if the fade has ended: this is its last value.
         */
        bool Step(int (&colour)[3]);

    private:

        int current_[3] = {0, 0, 0};

        int target_[3] = {0, 0, 0};

        int step_[3] = {0, 0, 0};

        /**
         * Indicates that the values to reach have been reached.
         */
        bool reached_ = false;
};
