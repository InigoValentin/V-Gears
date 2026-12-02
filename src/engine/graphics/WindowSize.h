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

namespace Ogre{class RenderWindow;}

/**
 * Asks the window system to give a window a size.
 *
 * Ogre::RenderWindow::resize only changes what Ogre thinks the size is on some window systems, so
 * the window itself is resized directly where it is known to be needed. The window system answers
 * later, and the game reads the size the window really has every frame.
 *
 * @param[in] window The window to resize.
 * @param[in] width New width of the window, in pixels.
 * @param[in] height New height of the window, in pixels.
 */
void SetWindowSize(Ogre::RenderWindow* window, const unsigned int width, const unsigned int height);

/**
 * Switches a window to or from full screen at the resolution of the desktop.
 *
 * The video mode of the monitor is not changed: the window system makes the window cover the
 * monitor, and the game fits itself to the size the window gets. This works the same under X11
 * and Wayland, where the video mode can not be changed.
 *
 * @param[in] window The window to switch.
 * @param[in] full_screen True to cover the monitor, false to go back to a window.
 */
void SetWindowFullScreen(Ogre::RenderWindow* window, const bool full_screen);

/**
 * Tells whether a window covers the monitor in full screen mode, as the window system says. It can
 * change without the game asking, for example with a shortcut of the window manager.
 *
 * @param[in] window The window to check.
 * @return True if the window is in full screen mode.
 */
bool IsWindowFullScreen(Ogre::RenderWindow* window);
