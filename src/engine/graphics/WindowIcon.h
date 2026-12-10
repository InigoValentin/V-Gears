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

namespace Ogre{class RenderWindow;}

/**
 * Gives the window of the game the logo of V-Gears as its icon, which Ogre doesn't set.
 *
 * Under X11 the icons (logo/icons, in several sizes) are in the executable, and they are given to the window manager
 * as _NET_WM_ICON. The window also gets the class v-gears (WM_CLASS), the StartupWMClass of v-gears.desktop, so the
 * desktop knows which application it is. Under Windows the icon is the one of the executable (src/app/v-gears.rc). Elsewhere nothing is done:
 * Wayland shells take the icon of the desktop file, and Android the one of the package.
 *
 * Call it once the window exists, after the codec plugins of Ogre are loaded (the icons are PNG files).
 *
 * @param[in] window The window of the game.
 */
void SetWindowIcon(Ogre::RenderWindow* window);
