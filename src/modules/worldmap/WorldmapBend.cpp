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

#include "modules/worldmap/WorldmapBend.h"
#include <cmath>
#include <OgreGpuProgramManager.h>
#include <OgreGpuProgramParams.h>
#include <OgreHighLevelGpuProgram.h>
#include <OgreHighLevelGpuProgramManager.h>
#include <OgreLogManager.h>
#include <OgreResourceGroupManager.h>
#include <OgreTechnique.h>

namespace{

    /*
     * The bend, the same in both languages. The depth is the one in front of the camera, and x the distance to the
     * middle of the view; both are taken before the vertex goes down, as ff7.exe does.
     */
    #define VGEARS_BEND_BODY \
      "    vec4 world = world_matrix * position;\n" \
      "    vec4 view = view_matrix * world;\n" \
      "    float depth = -view.z;\n" \
      "    float d = depth * 1024.0 - bend_start;\n" \
      "    if (d > 0.0){\n" \
      "        float drop = d / 64.0 + abs(view.x / depth) * bend_pixels / 32.0;\n" \
      "        world.y -= drop * drop / 4096.0;\n" \
      "        view = view_matrix * world;\n" \
      "    }\n" \
      "    gl_Position = projection_matrix * view;\n" \
      "    v_depth = abs(view.z);\n"

    /*
     * The colour of the texture, and the fog of the scene (linear, as the world map sets it), by the depth.
     */
    #define VGEARS_BEND_FRAGMENT_BODY \
      "    vec4 colour = texture2D(terrain_texture, v_uv);\n" \
      "    if (fog_params.w > 0.0){\n" \
      "        float amount = clamp((fog_params.z - v_depth) * fog_params.w, 0.0, 1.0);\n" \
      "        colour.rgb = mix(fog_colour.rgb, colour.rgb, amount);\n" \
      "    }\n" \
      "    gl_FragColor = colour;\n"

    #define VGEARS_BEND_UNIFORMS \
      "uniform mat4 world_matrix;\n" \
      "uniform mat4 view_matrix;\n" \
      "uniform mat4 projection_matrix;\n" \
      "uniform float bend_start;\n" \
      "uniform float bend_pixels;\n"

#ifdef __ANDROID__
    const char* const LANGUAGE = "glsles";

    const char* const VERTEX_SHADER =
      "#version 100\n"
      VGEARS_BEND_UNIFORMS
      "attribute vec4 vertex;\n"
      "attribute vec2 uv0;\n"
      "varying mediump vec2 v_uv;\n"
      "varying highp float v_depth;\n"
      "void main(){\n"
      "    vec4 position = vertex;\n"
      VGEARS_BEND_BODY
      "    v_uv = uv0;\n"
      "}\n";

    const char* const FRAGMENT_SHADER =
      "#version 100\n"
      "precision mediump float;\n"
      "uniform sampler2D terrain_texture;\n"
      "uniform vec4 fog_params;\n"
      "uniform vec4 fog_colour;\n"
      "varying mediump vec2 v_uv;\n"
      "varying highp float v_depth;\n"
      "void main(){\n"
      VGEARS_BEND_FRAGMENT_BODY
      "}\n";
#else
    const char* const LANGUAGE = "glsl";

    const char* const VERTEX_SHADER =
      "#version 120\n"
      VGEARS_BEND_UNIFORMS
      "varying vec2 v_uv;\n"
      "varying float v_depth;\n"
      "void main(){\n"
      "    vec4 position = gl_Vertex;\n"
      VGEARS_BEND_BODY
      "    v_uv = gl_MultiTexCoord0.xy;\n"
      "}\n";

    const char* const FRAGMENT_SHADER =
      "#version 120\n"
      "uniform sampler2D terrain_texture;\n"
      "uniform vec4 fog_params;\n"
      "uniform vec4 fog_colour;\n"
      "varying vec2 v_uv;\n"
      "varying float v_depth;\n"
      "void main(){\n"
      VGEARS_BEND_FRAGMENT_BODY
      "}\n";
#endif

    const char* const VERTEX_PROGRAM = "VGears/WorldmapBend/Vertex";
    const char* const FRAGMENT_PROGRAM = "VGears/WorldmapBend/Fragment";
    const char* const SHARED_PARAMETERS = "WorldmapBend";

    /// Where the ground starts to go down, and the pixels of a unit of x / depth, until the camera sets them.
    const float DEFAULT_START = 5000.0f;
    const float DEFAULT_PIXELS = 800.0f;

    /// Creates a program the first time. False if the render system can't make it.
    bool CreateProgram(const char* name, const char* source, const Ogre::GpuProgramType type){
        Ogre::HighLevelGpuProgramManager& manager = Ogre::HighLevelGpuProgramManager::getSingleton();
        const Ogre::String& group = Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME;
        if (manager.resourceExists(name, group)) return !manager.getByName(name, group)->hasCompileError();
        if (!manager.isLanguageSupported(LANGUAGE)) return false;
        Ogre::HighLevelGpuProgramPtr program = manager.createProgram(name, group, LANGUAGE, type);
        program->setSource(source);
        program->load();
        if (program->hasCompileError()){
            Ogre::LogManager::getSingleton().logMessage(
              Ogre::String("The shader of the bend of the world map can't be compiled: ") + name
            );
            return false;
        }
        return true;
    }

    /// The values that the camera sets, shared by the programs of all the materials of the terrain.
    Ogre::GpuSharedParametersPtr GetSharedParameters(){
        Ogre::GpuProgramManager& manager = Ogre::GpuProgramManager::getSingleton();
        const auto& all = manager.getAvailableSharedParameters();
        if (all.find(SHARED_PARAMETERS) != all.end()) return manager.getSharedParameters(SHARED_PARAMETERS);
        Ogre::GpuSharedParametersPtr parameters = manager.createSharedParameters(SHARED_PARAMETERS);
        parameters->addConstantDefinition("bend_start", Ogre::GCT_FLOAT1);
        parameters->addConstantDefinition("bend_pixels", Ogre::GCT_FLOAT1);
        parameters->setNamedConstant("bend_start", DEFAULT_START);
        parameters->setNamedConstant("bend_pixels", DEFAULT_PIXELS);
        return parameters;
    }
}

namespace VGears{

    namespace WorldmapBend{

        void Apply(Ogre::Pass* pass, const Ogre::String& scheme){
            if (Ogre::GpuProgramManager::getSingletonPtr() == nullptr) return;
            if (!CreateProgram(VERTEX_PROGRAM, VERTEX_SHADER, Ogre::GPT_VERTEX_PROGRAM)) return;
            if (!CreateProgram(FRAGMENT_PROGRAM, FRAGMENT_SHADER, Ogre::GPT_FRAGMENT_PROGRAM)) return;
            GetSharedParameters();
            pass->setVertexProgram(VERTEX_PROGRAM);
            Ogre::GpuProgramParametersSharedPtr vertex = pass->getVertexProgramParameters();
            vertex->setNamedAutoConstant("world_matrix", Ogre::GpuProgramParameters::ACT_WORLD_MATRIX);
            vertex->setNamedAutoConstant("view_matrix", Ogre::GpuProgramParameters::ACT_VIEW_MATRIX);
            // With the frustum moved by the camera of the world map.
            vertex->setNamedAutoConstant("projection_matrix", Ogre::GpuProgramParameters::ACT_PROJECTION_MATRIX);
            vertex->addSharedParameters(SHARED_PARAMETERS);
            pass->setFragmentProgram(FRAGMENT_PROGRAM);
            Ogre::GpuProgramParametersSharedPtr fragment = pass->getFragmentProgramParameters();
            fragment->setNamedConstant("terrain_texture", 0);
            fragment->setNamedAutoConstant("fog_params", Ogre::GpuProgramParameters::ACT_FOG_PARAMS);
            fragment->setNamedAutoConstant("fog_colour", Ogre::GpuProgramParameters::ACT_FOG_COLOUR);
            // A generator of shaders (Android) makes its own technique for the materials that have none for the
            // scheme of the viewport, without these programs.
            pass->getParent()->setSchemeName(scheme);
        }

        void Set(const float start, const float pixels_per_unit){
            if (Ogre::GpuProgramManager::getSingletonPtr() == nullptr) return;
            Ogre::GpuProgramManager& manager = Ogre::GpuProgramManager::getSingleton();
            const auto& all = manager.getAvailableSharedParameters();
            if (all.find(SHARED_PARAMETERS) == all.end()) return;
            Ogre::GpuSharedParametersPtr parameters = manager.getSharedParameters(SHARED_PARAMETERS);
            parameters->setNamedConstant("bend_start", start);
            parameters->setNamedConstant("bend_pixels", pixels_per_unit);
        }

        float Drop(const float depth, const float x, const float start, const float pixels_per_unit){
            const float d = depth * 1024.0f - start;
            if (d <= 0.0f) return 0.0f;
            const float drop = d / 64.0f + std::abs(x / depth) * pixels_per_unit / 32.0f;
            return drop * drop / 4096.0f;
        }
    }
}
