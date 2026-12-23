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

#include "modules/worldmap/WorldmapTextures.h"
#include <memory>
#include <vector>
#include <OgreException.h>
#include <OgreHardwarePixelBuffer.h>
#include <OgreMaterialManager.h>
#include <OgreResourceGroupManager.h>
#include <OgreTechnique.h>
#include <OgreTextureManager.h>
#include <OgreViewport.h>
#include "engine/graphics/CameraManager.h"
#include "modules/worldmap/WorldmapBend.h"
#include "modules/worldmap/WorldmapData.h"
#include "formats/texture/TexFile.h"

namespace VGears {

    using namespace Ogre;

    float ToTextureCoordU(uint8 coord, uint16 id){
        return (float(coord) - float(WORLD_MAP_TEXTURES[id].u)) / float(WORLD_MAP_TEXTURES[id].width);
        //return (float(WORLD_MAP_TEXTURES[id].u) + float(coord)) / 256.0f;
    }

    float ToTextureCoordV(uint8 coord, uint16 id){
        return (float(coord) - float(WORLD_MAP_TEXTURES[id].v)) / float(WORLD_MAP_TEXTURES[id].height);
        //return (float(WORLD_MAP_TEXTURES[id].v) + float(coord)) / 640.0f;
    }

    struct ImageDataDeleter{

        void operator()(Ogre::ImageCodec::ImageData* image_data) const{
            OGRE_DELETE image_data;
        }
    };

    TexturePtr LoadWorldMapTexture(const std::string& name){
        const std::string texture_name = name + ".tex";
        Ogre::DataStreamPtr stream
          = ResourceGroupManager::getSingleton().openResource(
              texture_name, WORLD_MAP_RESOURCE_GROUP, nullptr, true
            );
        VGears::TexFile tex_file;
        tex_file.Read(stream);

        Ogre::MemoryDataStreamPtr pixel_data(tex_file.GetPixelData());
        std::unique_ptr<Ogre::ImageCodec::ImageData, ImageDataDeleter> image_data(
          tex_file.GetImageData()
        );
        TexturePtr texture = Ogre::TextureManager::getSingleton().createManual(
          std::string("WorldMapTex_") + name,
          ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME, TEX_TYPE_2D,
          image_data->width, image_data->height, 0, Ogre::PF_BYTE_RGBA, TU_STATIC
        );
        texture->getBuffer()->blitFromMemory(Ogre::PixelBox(
          image_data->width, image_data->height, 1, image_data->format,
          pixel_data->getPtr()
        ));
        return texture;
    }


    std::string LoadPaletteWorldMapTexture(const std::string& name, const int palette, const float fade){
        const std::string texture_name = "WorldMapPalette_" + name + "_" + std::to_string(palette)
          + (fade < 1.0f ? "_" + std::to_string(static_cast<int>(fade * 255)) : "");
        if (Ogre::TextureManager::getSingleton().resourceExists(texture_name)) return texture_name;
        Ogre::DataStreamPtr stream = ResourceGroupManager::getSingleton().openResource(
          name + ".tex", WORLD_MAP_RESOURCE_GROUP, nullptr, true
        );
        // A TEX file: a header of 0xEC bytes, the palettes (BGRA, the entries of all of them one after the
        // other) and the pixels, one byte each.
        std::vector<uint8> data(stream->size());
        if (!data.empty()) stream->read(data.data(), data.size());
        const auto value = [&data](const size_t offset) -> uint32_t{
            if (offset + 4 > data.size()) return 0;
            return data[offset] | (data[offset + 1] << 8) | (data[offset + 2] << 16)
              | (static_cast<uint32_t>(data[offset + 3]) << 24);
        };
        const uint32_t per_palette = value(0x34);
        const uint32_t width = value(0x3c);
        const uint32_t height = value(0x40);
        const uint32_t entries = value(0x58);
        const size_t colours = 0xec;
        const size_t pixels = colours + static_cast<size_t>(entries) * 4;
        if (width == 0 || height == 0 || width > 1024 || height > 1024
          || pixels + static_cast<size_t>(width) * height > data.size()){
            OGRE_EXCEPT(
              Ogre::Exception::ERR_INVALIDPARAMS, "Unexpected texture " + name, "LoadPaletteWorldMapTexture"
            );
        }
        std::vector<uint32_t> image(static_cast<size_t>(width) * height, 0);
        for (size_t i = 0; i < image.size(); ++ i){
            const size_t entry = data[pixels + i] + static_cast<size_t>(palette) * per_palette;
            if (entry >= entries) continue;
            const uint32_t colour = value(colours + entry * 4);
            // The entries without alpha are the transparent ones.
            if ((colour >> 24) == 0) continue;
            if (fade >= 1.0f){
                image[i] = colour | 0xff000000u;
                continue;
            }
            // Darker and more transparent, without depending on the vertex colours of the renderer.
            const auto part = [colour, fade](const int shift) -> uint32_t{
                return static_cast<uint32_t>(((colour >> shift) & 0xff) * fade);
            };
            image[i] = (static_cast<uint32_t>(255 * fade) << 24) | (part(16) << 16) | (part(8) << 8) | part(0);
        }
        TexturePtr texture = Ogre::TextureManager::getSingleton().createManual(
          texture_name, ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME, TEX_TYPE_2D, width, height, 0,
          Ogre::PF_BYTE_RGBA, TU_STATIC
        );
        texture->getBuffer()->blitFromMemory(
          Ogre::PixelBox(width, height, 1, Ogre::PF_A8R8G8B8, image.data())
        );
        return texture_name;
    }

    std::string LoadKeyedWorldMapTexture(const std::string& name){
        const std::string texture_name = "WorldMapKeyed_" + name;
        if (Ogre::TextureManager::getSingleton().resourceExists(texture_name)) return texture_name;
        Ogre::DataStreamPtr stream = ResourceGroupManager::getSingleton().openResource(
          name + ".tex", WORLD_MAP_RESOURCE_GROUP, nullptr, true
        );
        VGears::TexFile tex_file;
        tex_file.Read(stream);
        Ogre::MemoryDataStreamPtr pixel_data(tex_file.GetPixelData());
        std::unique_ptr<Ogre::ImageCodec::ImageData, ImageDataDeleter> image_data(tex_file.GetImageData());
        uint32_t* pixels = reinterpret_cast<uint32_t*>(pixel_data->getPtr());
        for (size_t i = 0; i < image_data->width * image_data->height; ++ i){
            pixels[i] = (pixels[i] & 0x00ffffff) == 0 ? 0 : (pixels[i] | 0xff000000);
        }
        TexturePtr texture = Ogre::TextureManager::getSingleton().createManual(
          texture_name, ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME, TEX_TYPE_2D,
          image_data->width, image_data->height, 0, Ogre::PF_BYTE_RGBA, TU_STATIC
        );
        texture->getBuffer()->blitFromMemory(Ogre::PixelBox(
          image_data->width, image_data->height, 1, image_data->format, pixel_data->getPtr()
        ));
        return texture_name;
    }

    /**
     * Animated textures (water, shores, rivers, waterfalls, swamps). The original game has sets of
     * frames named by the first one plus a number (ff7.exe 0x95b880: fall1-8, riv_l1-4, ...). The
     * triangles use the first frame, and the material of it shows the frames in turn.
     */
    struct AnimatedTextureSet{
        const char* prefix;
        int frames;
    };

    static const AnimatedTextureSet ANIMATED_TEXTURES[] = {
        {"we_s", 8}, {"fall", 8}, {"uf", 4}, {"lst", 4}, {"sst", 4}, {"rm", 4}, {"ds", 4}, {"sh", 4},
        {"ssee", 4}, {"riv_l", 4}, {"ds_s", 4}, {"sh_s", 4}, {"sse_s", 4}, {"swp", 4}, {"dsee", 4},
        {"shlm_", 4}, {"des0", 4}, {"edes0", 4}, {"rivs", 4}
    };

    /** Seconds that each frame of the animated textures lasts (the original timing is not known). */
    static const float ANIMATED_TEXTURE_FRAME_SECONDS = 0.125f;

    void AnimateWorldMapTextures(const float delta_time){
        static float elapsed = 0;
        static long last_step = -1;
        elapsed += delta_time;
        const long step = static_cast<long>(elapsed / ANIMATED_TEXTURE_FRAME_SECONDS);
        if (step == last_step) return;
        last_step = step;
        for (const AnimatedTextureSet& set : ANIMATED_TEXTURES){
            MaterialPtr material = Ogre::MaterialManager::getSingleton().getByName(
              std::string("WorldMap_") + set.prefix + "1"
            );
            if (material.isNull()) continue;
            const std::string frame_name = std::string(set.prefix) + std::to_string(step % set.frames + 1);
            const std::string texture_name = std::string("WorldMapTex_") + frame_name;
            try{
                if (!Ogre::TextureManager::getSingleton().resourceExists(texture_name)){
                    if (!ResourceGroupManager::getSingleton().resourceExists(
                      WORLD_MAP_RESOURCE_GROUP, frame_name + ".tex"
                    )) continue;
                    LoadWorldMapTexture(frame_name);
                }
                material->getTechnique(0)->getPass(0)->getTextureUnitState(0)->setTextureName(texture_name);
            }
            catch (const Ogre::Exception&){}
        }
    }

    MaterialPtr LoadTextureMaterial(uint16 texture_id){
        const std::string material_name
          = std::string("WorldMap_") + WORLD_MAP_TEXTURES[texture_id].name;
        MaterialPtr material
          = Ogre::MaterialManager::getSingleton().getByName(material_name);
        // The textures and materials are kept when a map is replaced, and the maps share them.
        if (material.isNull()){
            TexturePtr texture = LoadWorldMapTexture(WORLD_MAP_TEXTURES[texture_id].name);
            material = Ogre::MaterialManager::getSingleton().create(
              material_name, ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME
            );
            Pass* pass = material->getTechnique(0)->getPass(0);
            pass->createTextureUnitState(texture->getName());
            pass->setTextureFiltering(TFO_NONE);
            pass->setLightingEnabled(false);
            // The ground goes down with the distance, as in ff7.exe.
            Ogre::Viewport* viewport = CameraManager::getSingleton().getViewport();
            WorldmapBend::Apply(
              pass, viewport != nullptr ? viewport->getMaterialScheme() : Ogre::MaterialManager::DEFAULT_SCHEME_NAME
            );
        }
        return material;
    }

} // namespace VGears
