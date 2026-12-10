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

#ifdef __ANDROID__

#include <OgreGpuProgramParams.h>
#include <OgreHighLevelGpuProgram.h>
#include <OgreHighLevelGpuProgramManager.h>
#include <OgreResourceGroupManager.h>
#include "QuadShaders.h"

namespace{

    /**
     * The attribute names are the ones Ogre gives to the position, the colour and the first texture coordinates.
     */
    const char* const VERTEX_SHADER =
      "#version 100\n"
      "uniform vec2 view_offset;\n"
      "attribute vec4 vertex;\n"
      "attribute vec4 colour;\n"
      "attribute vec2 uv0;\n"
      "varying lowp vec4 v_colour;\n"
      "varying mediump vec2 v_uv;\n"
      "void main(){\n"
      "    gl_Position = vec4(vertex.xy + view_offset, vertex.z, 1.0);\n"
      "    v_colour = colour;\n"
      "    v_uv = uv0;\n"
      "}\n";

    /**
     * For lines and triangles in the coordinates of the scene (the debug drawing): the position goes through a matrix.
     */
    const char* const VERTEX_3D_SHADER =
      "#version 100\n"
      "uniform mat4 mvp;\n"
      "attribute vec4 vertex;\n"
      "attribute vec4 colour;\n"
      "varying lowp vec4 v_colour;\n"
      "varying mediump vec2 v_uv;\n"
      "void main(){\n"
      "    gl_Position = mvp * vec4(vertex.xyz, 1.0);\n"
      "    v_colour = colour;\n"
      "    v_uv = vec2(0.0);\n"
      "}\n";

    const char* const FRAGMENT_SHADER =
      "#version 100\n"
      "precision mediump float;\n"
      "uniform sampler2D quad_texture;\n"
      "varying lowp vec4 v_colour;\n"
      "varying mediump vec2 v_uv;\n"
      "void main(){\n"
      "    vec4 colour = texture2D(quad_texture, v_uv) * v_colour;\n"
      "    if (colour.a <= 0.0) discard;\n"
      "    gl_FragColor = colour;\n"
      "}\n";

    const char* const FLAT_FRAGMENT_SHADER =
      "#version 100\n"
      "precision mediump float;\n"
      "varying lowp vec4 v_colour;\n"
      "varying mediump vec2 v_uv;\n"
      "void main(){\n"
      "    if (v_colour.a <= 0.0) discard;\n"
      "    gl_FragColor = v_colour;\n"
      "}\n";

    const char* const VERTEX_3D_PROGRAM = "VGears/Quad/Vertex3d";
    const char* const VERTEX_PROGRAM = "VGears/Quad/Vertex";
    const char* const FRAGMENT_PROGRAM = "VGears/Quad/Fragment";
    const char* const FLAT_FRAGMENT_PROGRAM = "VGears/Quad/FlatFragment";
}

namespace QuadShaders{

    void Apply(Ogre::Pass* pass, const bool textured){
        Ogre::HighLevelGpuProgramManager& manager = Ogre::HighLevelGpuProgramManager::getSingleton();
        const Ogre::String& group = Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME;
        if (!manager.resourceExists(VERTEX_PROGRAM, group)){
            Ogre::HighLevelGpuProgramPtr program = manager.createProgram(
              VERTEX_PROGRAM, group, "glsles", Ogre::GPT_VERTEX_PROGRAM
            );
            program->setSource(VERTEX_SHADER);
            program->load();
        }
        if (!manager.resourceExists(FRAGMENT_PROGRAM, group)){
            Ogre::HighLevelGpuProgramPtr program = manager.createProgram(
              FRAGMENT_PROGRAM, group, "glsles", Ogre::GPT_FRAGMENT_PROGRAM
            );
            program->setSource(FRAGMENT_SHADER);
            program->load();
        }
        if (!manager.resourceExists(FLAT_FRAGMENT_PROGRAM, group)){
            Ogre::HighLevelGpuProgramPtr program = manager.createProgram(
              FLAT_FRAGMENT_PROGRAM, group, "glsles", Ogre::GPT_FRAGMENT_PROGRAM
            );
            program->setSource(FLAT_FRAGMENT_SHADER);
            program->load();
        }
        pass->setVertexProgram(VERTEX_PROGRAM);
        if (textured){
            pass->setFragmentProgram(FRAGMENT_PROGRAM);
            pass->getFragmentProgramParameters()->setNamedConstant("quad_texture", 0);
        }
        else pass->setFragmentProgram(FLAT_FRAGMENT_PROGRAM);
    }

    void Apply3d(Ogre::Pass* pass){
        Ogre::HighLevelGpuProgramManager& manager = Ogre::HighLevelGpuProgramManager::getSingleton();
        const Ogre::String& group = Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME;
        if (!manager.resourceExists(VERTEX_3D_PROGRAM, group)){
            Ogre::HighLevelGpuProgramPtr program = manager.createProgram(
              VERTEX_3D_PROGRAM, group, "glsles", Ogre::GPT_VERTEX_PROGRAM
            );
            program->setSource(VERTEX_3D_SHADER);
            program->load();
        }
        // The fragment shader is the one of the plain colour.
        Apply(pass, false);
        pass->setVertexProgram(VERTEX_3D_PROGRAM);
    }

    void Use3d(
      Ogre::SceneManager& scene_manager, Ogre::RenderSystem& render_system, Ogre::Pass* pass,
      const Ogre::Matrix4& matrix
    ){
        scene_manager._setPass(pass, true, false);
        pass->getVertexProgramParameters()->setNamedConstant("mvp", matrix);
        render_system.bindGpuProgramParameters(
          Ogre::GPT_VERTEX_PROGRAM, pass->getVertexProgramParameters(), Ogre::GPV_ALL
        );
        render_system.bindGpuProgramParameters(
          Ogre::GPT_FRAGMENT_PROGRAM, pass->getFragmentProgramParameters(), Ogre::GPV_ALL
        );
    }

    void Use(
      Ogre::SceneManager& scene_manager, Ogre::RenderSystem& render_system, Ogre::Pass* pass,
      const Ogre::Vector2& offset
    ){
        scene_manager._setPass(pass, true, false);
        // Ogre binds the values of the programs when it draws an object of the scene, not for this.
        pass->getVertexProgramParameters()->setNamedConstant("view_offset", offset);
        render_system.bindGpuProgramParameters(
          Ogre::GPT_VERTEX_PROGRAM, pass->getVertexProgramParameters(), Ogre::GPV_ALL
        );
        render_system.bindGpuProgramParameters(
          Ogre::GPT_FRAGMENT_PROGRAM, pass->getFragmentProgramParameters(), Ogre::GPV_ALL
        );
    }
}

#endif
