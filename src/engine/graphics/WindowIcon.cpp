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

#include <OgreRenderWindow.h>
#include "engine/graphics/WindowIcon.h"

#if defined(VGEARS_WINDOW_ICON_DATA)
#include <cstddef>
#include <vector>
#include <OgreColourValue.h>
#include <OgreDataStream.h>
#include <OgreImage.h>
#include <OgreLogManager.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>

/** A PNG file of logo/icons, in WindowIconData.cpp, which CMake generates. */
struct WindowIconFile{
    const unsigned char* data;
    std::size_t size;
};
extern const WindowIconFile WINDOW_ICON_FILES[];
extern const std::size_t WINDOW_ICON_FILE_COUNT;

void SetWindowIcon(Ogre::RenderWindow* window){
    Display* display = nullptr;
    Window x_window = 0;
    window->getCustomAttribute("DISPLAY", &display);
    window->getCustomAttribute("WINDOW", &x_window);
    if (display == nullptr || x_window == 0) return;
    // WM_CLASS, which Ogre doesn't set either: the desktop links the window to v-gears.desktop (StartupWMClass) by it,
    // so the running game shows on the entry of the menu or the task bar.
    char class_name[] = "v-gears";
    XClassHint class_hint = {class_name, class_name};
    XSetClassHint(display, x_window, &class_hint);
    // _NET_WM_ICON: for each size the width, the height and the ARGB pixels, row by row. A property of format 32 is an
    // array of long, whatever the size of a long is.
    std::vector<unsigned long> icon;
    for (std::size_t f = 0; f < WINDOW_ICON_FILE_COUNT; ++ f){
        try{
            Ogre::DataStreamPtr stream(new Ogre::MemoryDataStream(
              const_cast<unsigned char*>(WINDOW_ICON_FILES[f].data), WINDOW_ICON_FILES[f].size, false, true
            ));
            Ogre::Image image;
            image.load(stream, "png");
            const unsigned int width = image.getWidth();
            const unsigned int height = image.getHeight();
            icon.push_back(width);
            icon.push_back(height);
            for (unsigned int y = 0; y < height; ++ y)
                for (unsigned int x = 0; x < width; ++ x) icon.push_back(image.getColourAt(x, y, 0).getAsARGB());
        }
        catch (const Ogre::Exception& e){
            Ogre::LogManager::getSingleton().logWarning("The window icon could not be read: " + e.getDescription());
            return;
        }
    }
    if (icon.empty()) return;
    XChangeProperty(
      display, x_window, XInternAtom(display, "_NET_WM_ICON", False), XA_CARDINAL, 32, PropModeReplace,
      reinterpret_cast<const unsigned char*>(icon.data()), static_cast<int>(icon.size())
    );
    XFlush(display);
}

#elif defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

void SetWindowIcon(Ogre::RenderWindow* window){
    HWND hwnd = nullptr;
    window->getCustomAttribute("WINDOW", &hwnd);
    if (hwnd == nullptr) return;
    // Icon 1 of the executable, in src/app/v-gears.rc. Windows picks the sizes it needs from the .ico file.
    HINSTANCE instance = GetModuleHandle(nullptr);
    HANDLE big_icon = LoadImage(
      instance, MAKEINTRESOURCE(1), IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), 0
    );
    HANDLE small_icon = LoadImage(
      instance, MAKEINTRESOURCE(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0
    );
    if (big_icon != nullptr) SendMessage(hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(big_icon));
    if (small_icon != nullptr) SendMessage(hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(small_icon));
}

#else

void SetWindowIcon(Ogre::RenderWindow*){}

#endif
