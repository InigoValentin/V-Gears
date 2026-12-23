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



namespace VGears {

    /// Rotation speed of the camera of the snow map when it turns to the next pole, in radians per second.
    static const float CAMERA_ROTATION_SPEED = 1.5f;

    /**
     * How much the camera turns each frame (at 30 frames per second) with L1 and R1 and with left and right, in units
     * of 4096 for a full turn (ff7.exe 0x745063: 2 << 3). It is doubled when the player is not moving forward or back,
     * and each button adds its own turn.
     */
    static const float CAMERA_TURN_STEP = 16.0f;
    /// What the camera that is drawn keeps of the angle that it is behind its target each frame (0x7459ca: 15 / 16).
    static const float CAMERA_YAW_KEEP = 15.0f / 16.0f;

    /*
     * The camera of ff7.exe. Its units: a distance of 4096 is a world unit (a mesh is 8192), and an angle of 4096 is a
     * whole turn. The camera looks at the active entity (its height is smoothed) from `distance`, turned around X by
     * `tilt` (0x744a8e): 2048 looks parallel to the ground, and each unit less looks more down, so the angle over the
     * ground is (2048 - tilt) * 360 / 4096 degrees.
     *
     * There are 4 views (0xdeda9c). 0 is the default one, high and far, and always looks north. 1 is low and close, and
     * also looks north. 2 is low and close, and turns with L1 and R1. 3 is the one of the Highwind. L1 and R1 change
     * view 0 or 1 to 2, and L2 or R2 change between 0 and 2 (0x744c08), but not in WM2 (always 2), in WM3 nor in the
     * Highwind.
     */

    /// Tilt of each view (0x95b118).
    static const float CAMERA_VIEW_TILTS[4] = {1500.0f, 1800.0f, 1800.0f, 1800.0f};

    /// Distance of each view (0x95b128).
    static const float CAMERA_VIEW_DISTANCES[4] = {10000.0f, 7000.0f, 7000.0f, 4000.0f};

    /// The view of the Highwind.
    static const int CAMERA_FLIGHT_VIEW = 3;

    /**
     * Tilt of the camera of the Highwind, before the height of the Highwind is added to it (in the units of the game,
     * divided by 32), at 0x745d58.
     */
    static const float CAMERA_FLIGHT_TILT = 1750.0f;

    /**
     * Projection distance H (0x95b0a0), in pixels of a screen 240 high: the vertical field of view is
     * 2 * atan(120 / H), 33.4 degrees.
     */
    static const float CAMERA_PROJECTION = 400.0f;

    /// Projection distance H of the Highwind (0x745a3d), a field of view of 61.9 degrees.
    static const float CAMERA_FLIGHT_PROJECTION = 200.0f;

    /**
     * Row of the screen (of 240) where the active entity is in view 0 (the centre), the other views (0x7435cc) and the
     * Highwind (0x745a3d).
     */
    static const float CAMERA_VIEW_0_ROW = 120.0f;
    static const float CAMERA_VIEW_ROW = 160.0f;
    static const float CAMERA_FLIGHT_ROW = 90.0f;

    /**
     * What ff7.exe keeps of the old value each frame (at 30 frames per second) when it moves the camera to a new one:
     * the tilt, the distance and the row move a quarter of the way (0x745c6e), the height of the entity an eighth.
     */
    static const float CAMERA_KEEP = 0.75f;
    static const float CAMERA_HEIGHT_KEEP = 0.875f;

    /**
     * Seconds that the camera takes to change to the one of the Highwind and back (0x745b48: it speeds up to the
     * middle and slows down, 16 frames).
     */
    static const float CAMERA_FLIGHT_BLEND_TIME = 16.0f / 30.0f;

    /**
     * Where the ground starts to go down (WorldmapBend): a quarter of the depth in front of the camera, in units of the
     * game (0xdf5bc0, set at 0x745a3d: 5000, and 2500 with the Highwind).
     */
    static const float CAMERA_BEND_START = 5000.0f;
    static const float CAMERA_FLIGHT_BEND_START = 2500.0f;

    /// Closest distance of the flying vehicles to the ground.
    static const float FLIGHT_MIN_CLEARANCE = 0.1f;

    /**
     * Highest terrain height the submarine can reach in WM2. The terrain above it is the top
     * layer. The submarine can move over all terrain types below this height.
     *
     * @todo The value was chosen from the height distribution of the WM2 triangles, and not
     * verified against the original game.
     */
    static const float UNDERWATER_MAX_HEIGHT = -0.3f;

    /**
     * Enables the submarine height limit of WM2.
     *
     * The submarine can't go over terrain that is closer than FLIGHT_MIN_CLEARANCE to the
     * ceiling.
     */
    static const bool UNDERWATER_HEIGHT_LIMIT_ENABLED = true;

    /**
     * Degrees to a side that the player tries to go when it can't go straight, so it follows coasts and rivers. Not in
     * the original game.
     */
    static const float SLIDE_ANGLE = 60.0f;

    /**
     * Function of the triangles that the entities on the ground can't enter, like the ones of a town: they run the
     * script and the movement that went into them is undone (ff7.exe 0x75c1c4, 0x758a65).
     */
    static const uint8 BLOCKING_FUNCTION_ID = 7;

}
