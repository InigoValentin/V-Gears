/*
 * Copyright (C) 2026 The V-Gears Team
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

#ifdef __ANDROID__

#include <string>
#include <android/native_window.h>

namespace VGears{
    namespace AndroidApp{

        /**
         * Draws a message on the window, without the engine: the pixels of the window are written directly, and the text
         * is drawn with FreeType and a font of the system. For when the game can't start.
         *
         * @param window The window.
         * @param title Title, in a bigger size.
         * @param text The message. Lines are wrapped to fit the window, and '\n' starts a new one.
         */
        void DrawMessage(ANativeWindow* window, const std::string& title, const std::string& text);

        /**
         * Checks that the game data directory has the game: the folders the installer makes (engine and game).
         */
        bool HasGameData(const std::string& directory);
    }
}

#endif
