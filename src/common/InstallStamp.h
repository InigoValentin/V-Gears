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

#include <map>
#include <string>
#include <vector>
#include <boost/filesystem.hpp>

namespace VGears{

    /**
     * The record of the installations of the game data in a directory (install.info).
     *
     * The installer writes it when an installation starts, as unfinished, and again when it finishes. It says what
     * was installed and with which version of the converted data, so the game and the verifier can tell when an
     * installation didn't finish, or when a part was converted by an older installer and must be installed again.
     */
    namespace InstallStamp{

        /**
         * Version of the converted data.
         *
         * Increase it when the installer converts something differently, and set the new number to the parts that
         * convert it in the list of RequiredVersion (InstallStamp.cpp), so the ones installed before have to be
         * installed again. The other parts stay as they are.
         *
         * - 1: First version of the record.
         * - 2: The converted data moved from "data" to "game".
         * - 3: The converted data is grouped by game area, and the terrain textures of the world map are in "game".
         * - 4: The items that enemies drop or that can be stolen are right.
         * - 5: The battle models say how they die as enemies.
         * - 6: The effects of the enemy attacks are recorded.
         * - 7: The effects of the limit breaks are recorded.
         * - 8: The movement of the battle animations goes forward, and the beams and what forms at the caster
         *   are recorded in their places.
         * - 9: The battle animations turn the whole model as the original ones do, and the effects say where
         *   the caster forms what it sends.
         * - 10: The world map has the names of its areas and its texts, and its scripts keep the calls between
         *   entities, the distances and the parameters of the windows. The default track of the world map is
         *   the right one.
         * - 11: The world map scripts keep the parameters of the calls of the heights, the camera, the effects,
         *   the points and the music.
         * - 12: The world map scripts name the calls that surface the submarine, load the map again, place the
         *   Midgar Zolom and detach an entity.
         * - 13: The defenses of the enemies are the ones used in battle, twice the ones of the game data.
         *   The kernel data has the order of the spells for the magic menu, what is said about the limit manuals
         *   and the materia that can be stolen.
         * - 14: Has the changes of both 12 and 13, which were made apart.
         * - 15: The field scripts run the opcodes that follow SPECIAL, the ones of the battle mode,
         *   result and encounter table, the ones that change the HP and MP of the party or read positions
         *   and directions, 2BYTE, SIN, COS and GAMEOVER, and the ones of movement PMOVA, PDIRA, PTURA,
         *   TURN, TURNW, ANIMB, CCANM and FCFIX. TURA has the frames and the way to turn in order. Also the limits of the saturated
         *   operations, RETTO, MULCK, FMUSC, SCRLP, BGROL, RTPAL, CPPAL2, ADPAL2, WMOVE, WREST and SWCOL. Also the operations of AKAO, and the sounds,
         *   which were one number off and in two operations were the side instead of the sound.
         *   Also the TRNSP, AMBNT and EYETX operations of KAWAI, BLINK, and the textures of the closed
         *   eyes of the field models.
         * - 16: The field scripts run the LIGHT operation of KAWAI and wait for it (KAWIW), and SHINE
         *   makes the chests and the materia glint. Also SBOBJ and RESET of KAWAI, BGMOVIE and MPDSP.
         * - 17: The tutorials of the menus are converted to game/field/tutorials, and the field scripts
         *   play them (TUTOR).
         * - 18: The kernel data has the attacks of the forms of Vincent, what the forms change and the AI that he
         *   follows while transformed. Also the reels of the Slots of Cait Sith.
         * - 19: The effects of the hits of Tifa's limits are recorded, to battle/effects/limit_hit, and the ones of
         *   Blade Beam, Finishing Touch, and the limits 69 and 79.
         * - 20: The effects can have shapes placed from the camera, or beside the target: Slow, Ultima and Pandora's
         *   Box are recorded, and others have shapes that were left out.
         * - 21: The attacks of the enemies have their additional effect, which tells the ones that flee.
         * - 22: The data of the reels of Cait Sith has what Transform adds to the stats.
         * - 23: And how Cait Sith grows with Transform.
         * - 24: The field models part also converts the models and the data of the motorbike chase.
         * - 25: The dialogs of the fields have the codes for numbers in columns, texts kept in the variables and
         *   characters of the same width, and keep the spaces between two of them.
         * - 26: The effects of Death Sentence and Roulette are recorded (their sounds and hits).
         * - 27: The enemy attack effects 42, 66, 83 and 147 are recorded, and limit 38.
         * - 28: The effects say when they change the projection distance of the battle (summons zoom with it).
         * - 29: The backgrounds of the fields have how their layers 2 and 3 move (size, scroll and parallax, from
         *   the triggers section), and the field scripts set the depth of those layers (BGPDH) instead of a
         *   parallax.
         * - 30: The dialogs of the fields have the codes for the characters that flash and the ones that change
         *   colour, and the characters after 'z'. The list of the sounds says where the sounds that repeat loop
         *   from.
         * - 31: The images of the interface have the symbols of the reels of the Slots of Cait Sith, and the ones
         *   of the reels of Tifa are as tall as the cells that ff7.exe draws.
         * - 32: The motorbike chase has the portraits, the health bars and the scores that ff7.exe draws over it,
         *   with their textures.
         * - 33: The models and the textures of the snowboard minigame are converted, and its courses and sky are read
         *   from ff7.exe.
         * - 34: The snowboard minigame has the font, the texts and the places of the time and the speed written over
         *   the race, the objects of its courses (snowboard_objects.lua), textured balloons, the gates of the Gold
         *   Saucer, what the goal does to the rider, the result of a race with its menu and pictures, and the
         *   recorded motion of the objects that tip over, fly off or move by themselves.
         * - 35: The enemies of the formations that hover (Blugu and the others that fly) are above the ground: their
         *   height had the sign of the Y axis of the models of the battles, that points down.
         * - 36: The fields clear the bank 6 of variables (the temporary variables read as words) when they start, as
         *   the bank 5, so the counters of the scripts start at zero.
         * - 37: The directions that the characters face after the SPLIT of the party were written as coordinates, and
         *   they stopped facing a wrong direction: they are in 256ths of a turn as in DIR.
         * - 38: The battles of the story and the bosses (escape counter of the scene 9 or more) can't be escaped from.
         * - 39: The field scripts set the animation that the models without "Idle" stand with as the standing
         *   one, so the player takes it again after walking.
         * - 40: The reach of the melee attacks in battle is read from ff7.exe (battle_rules.lua).
         * - 41: The layouts of the formations are read from ff7.exe: some battles had both sides in the same place.
         * - 42: The chocobos of the pen of the chocobo farm are yellow.
         * - 43: The green that fills what the first layer of some backgrounds leaves empty is
         *   transparent, and the tiles of each background layer go from far to near (the counter of
         *   the Junon weapon shop).
         * - 44: The byte comparisons of the field scripts only read the low byte of the words, so
         *   the president's mood can go up in the parade of the Junon dock.
         * - 45: The models of the fields keep their own scale, relative to the one of the field (the pickup
         *   of the Junon hotel is a small figure, not as big as a person).
         * - 46: The tracks of the chocobo race are converted (game/minigame/chocobo: meshes of the long and the short
         *   track and their skies, and the guides in chocobo.lua).
         * - 47: chocobo.lua has the lanes of the guides, the stats of the computer racers and the numbers of ff7.exe.
         * - 48: The models of the chocobo race are converted (game/minigame/chocobo/chocobo_NAME.mesh, with skeletons and animations).
         * - 49: The chocobo race has the tints of its racers (ChocoboData.tints, from the code of the game).
         * - 50: The chocobo race has the board of prizes (ChocoboData.board, from the tables of the game).
         * - 51: The polygons of the tracks of the chocobo race have a colour for each vertex, as in the original, not one
         *   for the whole polygon.
         * - 52: The tracks of the chocobo race have the objects of their scenery (images that face the camera).
         * - 53: The short track of the chocobo race has its scenery too.
         * - 54: The party opcode of the field scripts keeps the members it doesn't name (a script that sets the first two
         *   members of the party no longer removes the third).
         * - 55: The animation command of the field scripts that sets the default animation goes on with the animation
         *   that the model already shows, as the original does (the rolling stones kept the phase of their rotation).
         * - 56: The position command of the field scripts (XYZI) keeps the walkmesh triangle that the script gives, so the
         *   scripts that ask for the triangle of an entity that has not moved get the one of the original (the spots of
         *   the excavation of the bone village were never found).
         * - 57: The disk change command of the field scripts (DSKCG) sets the disk of the game, to play the version of
         *   the movies that the original plays from that disk.
         * - 58: The snowboard minigame reads the field of view of its camera from ff7.exe (it showed the race with the
         *   one of the field it was started from).
         * - 59: The snowboard minigame reads from ff7.exe the numbers of the end of the story (the jump off the end of
         *   the course, the lift, the wait and the fade to white and to black).
         * - 60: The names and descriptions of the kernel keep the characters that are not letters (the dot of the
         *   name of a weapon that was cut at the dot) and don't have
         *   empty characters in the middle.
         * - 61: The data of the chocobo race has the field of view of its screen.
         * - 62: The data of the chocobo race has the numbers of its chase camera.
         * - 63: The track of the chocobo race doesn't draw the faces that look away.
         * - 64: The track of the chocobo race draws both sides of its polygons again, and the sky is drawn behind everything.
         * - 65: The track of the chocobo race has its vertical axis the right way up.
         * - 66: The pictures over the chocobo race (heads, numbers, map, stamina) are recorded from ff7.exe.
         * - 67: The heads of the racers of the chocobo race have the palette (colour) of each racer, and the models have the tints of the game.
         * - 68: The pictures of the board of the bets of the chocobo race (cells, the racers they are for and the badges of the bets, with the corners of the tiles transparent, the column of the order of the racers, the background and panels of the screen, the digits of its numbers, the names of the racers, and the textures of each class of race, and the screen of the results of a race) are recorded from ff7.exe.
         * - 69: The background triggers (doors that open when the player is near) have their area, layer and behavior in the map file.
         * - 70: The entrances to a field (spawn points) are at the height of the floor of their triangle, not at the one of its first vertex.
         * - 71: The movies that are followed by a change of map are marked in the scripts, to fade out while they end.
         * - 72: The first layer of the backgrounds doesn't have animation groups (a tile of the corner of some fields
         *   blinked).
         * - 73: The first layer of the backgrounds hides the pure yellow that fills what it leaves empty, as it did with a
         *   green one (yellow noise showed in the gaps of some fields).
         * - 74: The backgrounds have the height over the followed entity of the point the screen scrolls to.
         * - 75: The backgrounds of the fields whose screen follows a diagonal of the range say so.
         * - 76: The isolated holes of the pictures of the backgrounds are painted, not hidden.
         * - 77: The kernel data has the AI scripts of the characters (Sephiroth fights by himself in the flashbacks).
         * - 78: The small groups of hidden pixels of empty colors inside the pictures of the backgrounds are painted, not
         *   hidden, so the dithered lights have no black noise.
         * - 81: The empty colors of a background that take a first color that is part of the picture, like the blue of a
         *   sky, are painted with it, so the sky has no black noise.
         * - 82: The empty colors of the layers in front of a background that take a first color that is part of the
         *   picture, where no sprite shows a pixel, are painted too, so the walls of some rooms have no black patches.
         * - 83: The fields have the arrows of the help (red ones on the exits, green ones on the ladders) and the scripts
         *   hide and show the pointer over the player (ARROW).
         * - 84: The groups of hidden pixels of empty colors that continue in the next tile, inside a uniform area of the first
         *   color (like a dithered line in a sky), are painted opaque, so the skies have no black noise. The groups that
         *   also have pixels of the first color are painted too.
         * - 85: The offsets of the models that the field scripts read from the variables are signed words, so a negative one
         *   (65504 for -32) is not an offset far away (the character is seen over the movie of the mine cart).
         * - 86: The frames of an animation with values that are not numbers or are far too big (the Cait Sith animation
         *   fghe) are replaced by the previous valid frame, so the bounds of the mesh are not huge and the model is not
         *   culled some of the time.
         * - 87: The script that jumps to another field (MAPJUMP) does not go on while the screen fades out, as the field is
         *   left at once in the original game, so the scripts that loop do not repeat their steps in each frame (the desert
         *   of Corel asked "Wanna ride?" in every screen).
         * - 88: The speed of the scripted walks (MSPED) does not depend on the scale of the field: the exe multiplies it by the
         *   scale, as it divides the positions by it, so fields with a scale other than 512 had the party walking 8 times too
         *   slow in the cutscenes.
         * - 89: The status immunities of the enemies are the clear bits of their status mask, not the set ones, so the
         *   common enemies are no longer immune to nearly everything and the bosses are immune to the harmful statuses
         *   (Zemzelett could not be manipulated).
         * - 90: The submarine minigame has its data: the textures of the panels, the maps, the points and the types of its
         *   stages and the mesh of the mines, in game/minigame/submarine.
         * - 91: The data of the submarine minigame also has the models of its ships (points, triangles and colours).
         * - 92: The data of the submarine minigame also has what the player's ship needs to be driven: the speeds, the
         *   tables of the controls and the numbers of its control and movement.
         * - 93: The data of the submarine minigame also has the record that sets the player's ship up (where it starts, its
         *   health, angles, the factor that scales its speeds, the camera and the model) and the number that is added to
         *   the digit of a cell to get the depth of its floor.
         * - 94: The data of the submarine minigame also has the panels that ff7.exe draws over it (the pieces of the
         *   textures of the HUD, with their places), and its textures are in ui/images/submarine.
         * - 95: The panels of the submarine minigame also have the pictures that the game draws with the flags of the
         *   panels (the help, the pause, the question to quit and the messages of the end), from the texture of the
         *   texts, and each picture says which texture it is from.
         * - 96: The quarters of the textures of the submarine minigame are saved with all their palettes (the pictures
         *   say which one they use), and its data has the time of a mission.
         * - 97: The panels of the submarine minigame also have the pictures of its warning lights.
         * - 98: The data of the submarine minigame has the numbers of the sonar and of the launchers.
         * - 99: The data of the submarine minigame has the number of mines, the damage of the mines and of the hits, and the
         *   shake.
         * - 100: The data of the submarine minigame has the numbers that make the vertices and the colours of the terrain.
         * - 101: The data of the submarine minigame has the colours and the width of the trails of the torpedoes, and the
         *   frames between the places of a trail.
         * - 102: The data of the submarine minigame has the colours and the size of the marks of the contacts of the sonar.
         * - 103: The data of the submarine minigame has the numbers of the column under a mine and of the fade of the mines.
         * - 104: The data of the submarine minigame has the five views of the camera and the numbers of its moves.
         * - 105: The data of the submarine minigame has the numbers of the shake of the screen when the ship is hit.
         * - 106: The data of the submarine minigame has the cones of the lock and of the aim of the enemies.
         * - 107: The data of the submarine minigame has the palettes of the answers of the question to quit.
         * - 108: The data of the submarine minigame has the alpha of the mines in the view of the map.
         * - 109: The data of the submarine minigame has the sounds and the music.
         * - 110: The data of the submarine minigame has the alarm and the changes of the music in the story.
         * - 111: The data of the motorbike chase has the sounds of its engines, and when they stop and fade.
         * - 112: The data of the motorbike chase has the sounds of the sword, of the collisions and of the engine of Cloud.
         * - 113: The data of the snowboard minigame has the sounds of the surface and of the bounces, and its music.
         * - 114: The data of the arena has the reels (battle/arena.lua) and the pictures of their symbols.
         */
        const int DATA_VERSION = 114;

        /**
         * Gets the last version of the data that changed what a part installs: the part has to be installed again
         * if it was installed with an older one.
         *
         * @param[in] part Name of the part, as in the command line of the installer.
         * @return The version. The current one for a part that is not known.
         */
        int RequiredVersion(const std::string& part);

        /**
         * Name of the file, in the installation directory.
         */
        extern const char* const FILE_NAME;

        /**
         * What the record says.
         */
        struct Stamp{

            /**
             * True if the last installation finished.
             */
            bool complete = false;

            /**
             * Version of the installer that made the last installation.
             */
            std::string installer;

            /**
             * When the last installation started, as "YYYY-MM-DD HH:MM:SS".
             */
            std::string date;

            /**
             * The disk of the last installation.
             */
            std::string disk;

            /**
             * The installed parts (as in the command line of the installer, like "fields"), with the version of
             * the data they were installed with. 0 if their installation didn't finish.
             */
            std::map<std::string, int> parts;

            /**
             * The parts of the installation that is in progress, or that didn't finish.
             */
            std::vector<std::string> installing;
        };

        /**
         * Reads the record of a directory.
         *
         * @param[in] directory The installation directory.
         * @param[out] stamp What it says.
         * @return False if there is no record.
         */
        bool Read(const boost::filesystem::path& directory, Stamp& stamp);

        /**
         * Writes the record of a directory.
         *
         * @param[in] directory The installation directory.
         * @param[in] stamp What to write.
         * @return False if it can't be written.
         */
        bool Write(const boost::filesystem::path& directory, const Stamp& stamp);

        /**
         * Starts an installation: the record says it is in progress.
         *
         * The parts installed before are kept. The ones of an installation that didn't finish, and are not
         * installed again now, are marked as not installed (version 0).
         *
         * @param[in,out] stamp The record of the directory. Empty if there was none.
         * @param[in] parts The parts that will be installed.
         * @param[in] installer Version of the installer.
         * @param[in] date When the installation starts.
         * @param[in] disk The disk.
         */
        void Start(
          Stamp& stamp, const std::vector<std::string>& parts, const std::string& installer,
          const std::string& date, const std::string& disk
        );

        /**
         * Finishes an installation: its parts are installed with the current version of the data.
         *
         * @param[in,out] stamp The record of the directory.
         */
        void Finish(Stamp& stamp);

        /**
         * Gets the parts installed with an older version of the data, or whose installation didn't finish.
         *
         * @param[in] stamp The record.
         * @return The names of the parts, sorted.
         */
        std::vector<std::string> Outdated(const Stamp& stamp);

        /**
         * Describes what is wrong with the installation of a directory, according to its record.
         *
         * @param[in] directory The installation directory.
         * @param[out] found True if there is a record. It can be null.
         * @return One sentence for each problem. Empty if there is none, or if there is no record.
         */
        std::vector<std::string> Problems(const boost::filesystem::path& directory, bool* found = nullptr);

        /**
         * Gets the current date and time, as written in the record.
         */
        std::string Now();
    }
}
