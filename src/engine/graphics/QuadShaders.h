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

#ifndef VGEARS_QUAD_SHADERS_H
#define VGEARS_QUAD_SHADERS_H

#ifdef __ANDROID__

#include <OgrePass.h>
#include <OgreRenderSystem.h>
#include <OgreMatrix4.h>
#include <OgreSceneManager.h>
#include <OgreVector2.h>

/**
 * Shaders for the quads of QuadWriter (background tiles, interface sprites and text).
 *
 * OpenGL ES has no fixed pipeline, which those draw with: the vertices are in the coordinates of the screen, moved by
 * an offset, with the colour of the vertex multiplied by the texture, and the pixels with no opacity are dropped.
 */
namespace QuadShaders{

    /**
     * Gives a pass the shader programs, creating them the first time.
     *
     * @param pass The pass of the material of the quads.
     * @param textured If true (the pass needs a texture unit) the colour is multiplied by the texture, if false it is the
     * colour of the vertex.
     */
    void Apply(Ogre::Pass* pass, bool textured = true);

    /**
     * Gives a pass the shaders for vertices in the coordinates of the scene, with a position and a colour, that are drawn
     * through a matrix (the lines and triangles of the debug drawing).
     */
    void Apply3d(Ogre::Pass* pass);

    /**
     * Like Use, for a pass of Apply3d.
     *
     * @param matrix The projection, view and world matrices multiplied.
     */
    void Use3d(
      Ogre::SceneManager& scene_manager, Ogre::RenderSystem& render_system, Ogre::Pass* pass,
      const Ogre::Matrix4& matrix
    );

    /**
     * Makes the render system ready to draw with the pass: sets the pass and the values of its programs.
     *
     * @param scene_manager The scene manager, which sets the pass.
     * @param render_system The render system.
     * @param pass The pass, with the programs of Apply.
     * @param offset Offset that moves the quads, in the coordinates of the screen.
     */
    void Use(
      Ogre::SceneManager& scene_manager, Ogre::RenderSystem& render_system, Ogre::Pass* pass,
      const Ogre::Vector2& offset = Ogre::Vector2::ZERO
    );
}

#endif

#endif
