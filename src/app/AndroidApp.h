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

#ifndef VGEARS_ANDROID_APP_H
#define VGEARS_ANDROID_APP_H

#ifdef __ANDROID__

#include <string>
#include <OgreRoot.h>
#include <OgreRenderWindow.h>
#include <OgreSceneManager.h>
#include <OgreViewport.h>

/**
 * The engine inside an Android activity.
 *
 * The activity is a NativeActivity (no Java code): android_main, in AndroidApp.cpp, waits for the window, gives the
 * engine the data directory of the app and runs it. The loop of the engine is driven from here, because the system
 * can take the window away (the app goes to the background) and give a new one back, and the messages of the
 * system (lifecycle, input) have to be read between frames.
 */
namespace VGears{
    namespace AndroidApp{

        /**
         * Creates the render window on the window of the activity.
         *
         * @param root The Ogre root, initialised without a window.
         * @param title Title of the window.
         * @return The render window, or null if the activity has no window.
         */
        Ogre::RenderWindow* CreateRenderWindow(Ogre::Root* root, const std::string& title);

        /**
         * Starts the Run-Time Shader System, which makes the shaders that the materials of the models need: they are
         * written for the fixed pipeline, which OpenGL ES doesn't have. Needs the shader library in
         * engine/rtshaderlib of the data directory.
         *
         * @param scene_manager The scene manager of the game.
         */
        void InitialiseShaderGenerator(Ogre::SceneManager* scene_manager);

        /**
         * Makes a viewport draw its scene with the shaders of the Run-Time Shader System.
         *
         * @param viewport The viewport that draws the scene of the game.
         */
        void UseShaderGenerator(Ogre::Viewport* viewport);

        /**
         * Runs the frames until the activity is closed. Replaces Ogre::Root::startRendering.
         *
         * @param root The Ogre root.
         */
        void RunLoop(Ogre::Root* root);
    }
}

#endif

#endif
