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

#include <OgreRenderWindow.h>
#if defined(__linux__) && !defined(__ANDROID__)
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#endif
#include "engine/graphics/WindowSize.h"

void SetWindowSize(Ogre::RenderWindow* window, const unsigned int width, const unsigned int height){
#if defined(__linux__) && !defined(__ANDROID__)
    // The GLX window of Ogre gives its display and window.
    Display* display = nullptr;
    Window x_window = 0;
    window->getCustomAttribute("DISPLAY", &display);
    window->getCustomAttribute("WINDOW", &x_window);
    if (display != nullptr && x_window != 0){
        XResizeWindow(display, x_window, width, height);
        XFlush(display);
        return;
    }
#endif
    window->resize(width, height);
}

void SetWindowFullScreen(Ogre::RenderWindow* window, const bool full_screen){
#if defined(__linux__) && !defined(__ANDROID__)
    Display* display = nullptr;
    Window x_window = 0;
    window->getCustomAttribute("DISPLAY", &display);
    window->getCustomAttribute("WINDOW", &x_window);
    if (display != nullptr && x_window != 0){
        // Asks the window manager, as the EWMH specification says, to add or remove the state.
        XEvent event = {};
        event.xclient.type = ClientMessage;
        event.xclient.window = x_window;
        event.xclient.message_type = XInternAtom(display, "_NET_WM_STATE", False);
        event.xclient.format = 32;
        event.xclient.data.l[0] = full_screen ? 1 : 0;
        event.xclient.data.l[1] = XInternAtom(display, "_NET_WM_STATE_FULLSCREEN", False);
        event.xclient.data.l[3] = 1;
        XSendEvent(
          display, DefaultRootWindow(display), False,
          SubstructureRedirectMask | SubstructureNotifyMask, &event
        );
        XFlush(display);
        return;
    }
#endif
    window->setFullscreen(full_screen, window->getWidth(), window->getHeight());
}

bool IsWindowFullScreen(Ogre::RenderWindow* window){
#if defined(__linux__) && !defined(__ANDROID__)
    Display* display = nullptr;
    Window x_window = 0;
    window->getCustomAttribute("DISPLAY", &display);
    window->getCustomAttribute("WINDOW", &x_window);
    if (display != nullptr && x_window != 0){
        // The list of states of the window: _NET_WM_STATE has atoms, one is the full screen.
        const Atom state = XInternAtom(display, "_NET_WM_STATE", False);
        const Atom full_screen = XInternAtom(display, "_NET_WM_STATE_FULLSCREEN", False);
        Atom type = 0;
        int format = 0;
        unsigned long count = 0;
        unsigned long remaining = 0;
        unsigned char* data = nullptr;
        bool found = false;
        if (
          XGetWindowProperty(
            display, x_window, state, 0, 64, False, XA_ATOM, &type, &format, &count, &remaining,
            &data
          ) == Success && data != nullptr
        ){
            const Atom* atoms = reinterpret_cast<const Atom*>(data);
            for (unsigned long i = 0; i < count; ++ i) if (atoms[i] == full_screen) found = true;
        }
        if (data != nullptr) XFree(data);
        return found;
    }
#endif
    return window->isFullScreen();
}
