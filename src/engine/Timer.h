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

#include <OgreSingleton.h>

/**
 * The game timer.
 */
class Timer : public Ogre::Singleton<Timer>{
    public:

        /**
         * Constructor.
         */
        Timer();

        /**
         * Retrieves the total system time.
         *
         * @return The total system time.
         * @todo What is the system time? What's the difference with game time?
         */
        float GetSystemTimeTotal();

        /**
         * Retrieves the system time difference.
         *
         * @return The system time difference.
         * @todo What is the system time? What's the difference with game time?
         */
        float GetSystemTimeDelta();

        /**
         * Retrieves the total game time.
         *
         * @return The total game time.
         * @todo What is the game time? What's the difference with system time?
         */
        float GetGameTimeTotal();

        /**
         * Retrieves the game time difference.
         *
         * @return The game time difference.
         * @todo What is the game time? What's the difference with system time?
         */
        float GetGameTimeDelta();

        /**
         * Adds time to the time.
         *
         * It can also be used to subtract time, but it will never get below 0.
         *
         * @param[in] time The time to add?
         * @todo What are the units? seconds?
         */
        void AddTime(const float time);

        /**
         * Sets the game timer.
         *
         * @param[in] timer The new game timer.
         * @todo Understand and document.
         */
        void SetGameTimer(const float timer);

        /**
         * Retrieves the game timer.
         *
         * @return The game timer.
         * @todo What is this timer? Why is it an int, but the setter accepts
         * float?
         */
        int GetGameTimer() const;

        /**
         * Sets the play time of the game.
         *
         * @param[in] seconds Time played, in seconds.
         */
        void SetPlayTime(const double seconds);

        /**
         * Retrieves the play time of the game.
         *
         * It is the game time that passed since it was last set: it follows the game speed, and stops when the game is paused with F5.
         *
         * @return Time played, in seconds.
         */
        double GetPlayTime() const;

        /**
         * The game speed: the one of F3, F4 and F5 (0 when the game is paused).
         *
         * @return The multiplier of the time of the game.
         */
        float GetGameTimeScale() const;

        /**
         * The time of a frame for the things that move with their own clock, like the minigames: the real time of the
         * frame, no longer than a maximum (a frame that took long because it was loading does not skip them forward),
         * by the game speed.
         *
         * @param[in] real_seconds Real time of the frame.
         * @param[in] maximum Longest real time that counts.
         * @return The time that passed in the game.
         */
        float GetGameFrameTime(const float real_seconds, const float maximum = 0.1f) const;

    private:

        /**
         * The total system time.
         */
        float system_time_total_;

        /**
         * The system time difference.
         */
        float system_time_delta_;

        /**
         * The total game time.
         */
        float game_time_total_;

        /**
         * The game time difference.
         */
        float game_time_delta_;

        /**
         * The game timer.
         */
        float game_timer_;

        /**
         * Time played, in seconds. A double, so the short frames still add up after many hours.
         */
        double play_time_;
};

