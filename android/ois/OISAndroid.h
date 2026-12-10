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

#ifndef VGEARS_ANDROID_OIS_H
#define VGEARS_ANDROID_OIS_H

#include <OIS/OIS.h>

/**
 * Input of the engine on Android.
 *
 * OIS has no backend for Android, and the engine talks to OIS (a keyboard and a mouse with listeners). The headers of
 * OIS are used as they are, and the keyboard, the mouse and the input manager here replace its platform code. The
 * activity feeds them with these functions, from the thread that runs the engine: the events are kept until the
 * engine captures them (every frame), so they can also be called from another thread.
 *
 * Touch is turned into the mouse (the engine uses the keyboard for the game) and the keys of a gamepad into the keyboard.
 */
namespace VGears{
    namespace AndroidInput{

        /**
         * Presses or releases a key.
         *
         * @param key The key the engine uses for the action.
         * @param pressed True when the key goes down, false when it goes up.
         * @param text The character the key types, 0 if it types none.
         */
        void InjectKey(OIS::KeyCode key, bool pressed, unsigned int text = 0);

        /**
         * Moves the pointer.
         *
         * @param x Position in pixels.
         * @param y Position in pixels.
         */
        void InjectPointerMove(int x, int y);

        /**
         * Presses or releases a pointer button.
         *
         * @param button The button.
         * @param pressed True when it goes down, false when it goes up.
         */
        void InjectPointerButton(OIS::MouseButtonID button, bool pressed);

        /**
         * Scrolls.
         *
         * @param amount Amount scrolled, positive up.
         */
        void InjectScroll(int amount);

        /**
         * Sets the size of the screen, the limits of the pointer.
         *
         * @param width Width in pixels.
         * @param height Height in pixels.
         */
        void SetScreenSize(int width, int height);
    }
}

#endif
