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
 * The glint of the chests and materia of the fields, which ff7.exe draws as a highlight that
 * moves over the model (the SHINE operation of KAWAI, 0x64dc80). Here it is a brightness that
 * rises and falls every so often.
 */
namespace Glint{

    /**
     * Seconds between two glints: the 100 frames that the setting of ff7.exe has by default.
     */
    const float PERIOD = 100.0f / 30.0f;

    /**
     * Seconds that a glint lasts.
     */
    const float DURATION = 16.0f / 30.0f;

    /**
     * The most that the glint adds to the colours of the model: 0x800 of 0x1000 in ff7.exe.
     */
    const float PEAK = 0.5f;

    /**
     * Gets the brightness the glint adds.
     *
     * @param[in] seconds Time since the glint started.
     * @return From 0 to PEAK.
     */
    float Level(const float seconds);
}
