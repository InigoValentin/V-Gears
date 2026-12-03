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

/**
 * The debug keys.
 *
 * They are hard coded: they can't be changed in the configuration files and they can't be used as
 * game controls. The function keys (F1 to F12), Shift and Control are reserved for them.
 *
 * - F1 to F12 alone: general tools (console, help, game speed, encounters, screenshot, menu).
 * - Shift + F1 to F12: debug overlays.
 * - Ctrl + Shift + F1 to F12: tools of the game, most of them depend on the current module.
 * - Alt combinations are not debug keys (Alt+F4 quits).
 */
namespace DebugKeys{

    /**
     * Checks if a key is reserved for the debug keys: the function keys, Shift and Control.
     * Reserved keys can't be assigned to game events.
     *
     * @param[in] button OIS key code.
     * @return True if the key is reserved.
     */
    bool IsReserved(const int button);

    /**
     * Runs the debug action of a key, if it has one.
     *
     * @param[in] button OIS key code of the key that has just been pressed.
     * @param[in] shift True if Shift is held.
     * @param[in] control True if Control is held.
     * @param[in] alt True if Alt is held.
     * @param[in] console_visible True if the console is open. Only the key that closes it works.
     * @return True if the key is a debug key and the event must not be used for anything else.
     */
    bool Handle(
      const int button, const bool shift, const bool control, const bool alt,
      const bool console_visible
    );

    /**
     * Draws the help overlay and the short notice of the last action. Call it every frame.
     *
     * @param[in] delta_time Seconds since the last frame (real time, not game time).
     */
    void Draw(const float delta_time);

}
