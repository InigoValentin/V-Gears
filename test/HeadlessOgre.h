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

#include <OgreDefaultHardwareBufferManager.h>
#include <OgreManualObject.h>
#include <OgreMaterialManager.h>
#include <OgreMeshManager.h>
#include <OgreResourceGroupManager.h>
#include <OgreFontManager.h>
#include <OgreHardwarePixelBuffer.h>
#include <OgrePixelFormat.h>
#include "engine/ApplicationInterface.h"
#include <OgreRoot.h>
#include <OgreSceneManager.h>
#include <OgreTexture.h>
#include <OgreTextureManager.h>
#include <memory>
#include "NullRenderSystem.h"
#include "TestLog.h"

/**
 * Ogre started without a window, a render system or plugins, for the tests of the classes that use scene nodes,
 * meshes and materials. Nothing is drawn: the hardware buffers are made in memory.
 */
namespace HeadlessOgre{

    /** The pixels of a texture, kept in memory. */
    class StubPixelBuffer : public Ogre::HardwarePixelBuffer{

        public:

            StubPixelBuffer(const size_t width, const size_t height, const size_t depth, const Ogre::PixelFormat format):
              Ogre::HardwarePixelBuffer(width, height, depth, format, Ogre::TU_STATIC, false, false),
              data_(std::max<size_t>(1, width * height * depth * Ogre::PixelUtil::getNumElemBytes(format))){}

            void blitFromMemory(const Ogre::PixelBox& source, const Ogre::Box&) override{
                lastWritten_ = source.getWidth() * source.getHeight();
            }

            void blitToMemory(const Ogre::Box&, const Ogre::PixelBox&) override{}

            void readData(size_t offset, size_t length, void* destination) override{
                if (offset + length <= data_.size()) std::copy_n(data_.begin() + offset, length, static_cast<unsigned char*>(destination));
            }

            void writeData(size_t offset, size_t length, const void* source, bool) override{
                if (offset + length <= data_.size()) std::copy_n(static_cast<const unsigned char*>(source), length, data_.begin() + offset);
            }

            size_t lastWritten_ = 0;

        protected:

            Ogre::PixelBox lockImpl(const Ogre::Box& box, LockOptions) override{
                return Ogre::PixelBox(box, mFormat, data_.data());
            }

            void* lockImpl(size_t offset, size_t, LockOptions) override{return data_.data() + std::min(offset, data_.size() - 1);}

            void unlockImpl() override{}

        private:

            std::vector<unsigned char> data_;
    };

    /** A texture that has no pixels anywhere: there is nothing to draw it with. */
    class StubTexture : public Ogre::Texture{

        public:

            StubTexture(
              Ogre::ResourceManager* creator, const Ogre::String& name, Ogre::ResourceHandle handle,
              const Ogre::String& group, bool is_manual, Ogre::ManualResourceLoader* loader
            ): Ogre::Texture(creator, name, handle, group, is_manual, loader){}

            ~StubTexture(){unload();}

            const Ogre::HardwarePixelBufferSharedPtr& getBuffer(size_t, size_t) override{
                if (buffer_ == nullptr) buffer_.reset(new StubPixelBuffer(
                  std::max<size_t>(1, mWidth), std::max<size_t>(1, mHeight), std::max<size_t>(1, mDepth),
                  mFormat == Ogre::PF_UNKNOWN ? Ogre::PF_BYTE_RGBA : mFormat
                ));
                return buffer_;
            }

        protected:

            void createInternalResourcesImpl() override{}

            void freeInternalResourcesImpl() override{}

            void prepareImpl() override{}

            void unprepareImpl() override{}

            void loadImpl() override{}

            void unloadImpl() override{}

        private:

            Ogre::HardwarePixelBufferSharedPtr buffer_;
    };

    /** The texture manager that a render system gives, with textures that do nothing. */
    class StubTextureManager : public Ogre::TextureManager{

        public:

            StubTextureManager(){mLoadOrder = 75.0f;}

            Ogre::PixelFormat getNativeFormat(Ogre::TextureType, Ogre::PixelFormat format, int) override{return format;}

            bool isHardwareFilteringSupported(Ogre::TextureType, Ogre::PixelFormat, int, bool = true) override{return false;}

        protected:

            Ogre::Resource* createImpl(
              const Ogre::String& name, Ogre::ResourceHandle handle, const Ogre::String& group, bool is_manual,
              Ogre::ManualResourceLoader* loader, const Ogre::NameValuePairList*
            ) override{return new StubTexture(this, name, handle, group, is_manual, loader);}
    };

    /** A window of 1280x720 pixels that is nowhere. */
    class NullWindow : public Ogre::RenderWindow{

        public:

            NullWindow(){
                mWidth = 1280;
                mHeight = 720;
                mActive = true;
            }

            void create(const Ogre::String&, unsigned int, unsigned int, bool, const Ogre::NameValuePairList*) override{}

            void destroy() override{}

            void resize(unsigned int, unsigned int) override{}

            void reposition(int, int) override{}

            bool isClosed() const override{return false;}

            void copyContentsToMemory(const Ogre::Box&, const Ogre::PixelBox&, FrameBuffer) override{}

            bool requiresTextureFlipping() const override{return false;}
    };

    /** The application of the tests: it only has a window. */
    class NullApplication : public VGears::ApplicationInterface{

        public:

            Ogre::RenderWindow* getRenderWindow() override{return &window;}

            Ogre::OverlaySystem* GetOverlaySystem() override{return nullptr;}

            NullWindow window;
    };

    struct Context{

        std::unique_ptr<Ogre::Root> root;
        std::unique_ptr<NullRenderSystem> render_system;
        std::unique_ptr<Ogre::DefaultHardwareBufferManager> buffers;
        std::unique_ptr<StubTextureManager> textures;
        std::unique_ptr<Ogre::FontManager> fonts;
        Ogre::SceneManager* scene = nullptr;

        Context(){
            if (Ogre::Root::getSingletonPtr() == nullptr) root.reset(new Ogre::Root("", "", ""));
            TestLog::Ensure();
            buffers.reset(new Ogre::DefaultHardwareBufferManager());
            Ogre::MaterialManager::getSingleton().initialise();
            scene = Ogre::Root::getSingleton().createSceneManager("DefaultSceneManager", "Scene");
            // The groups of resources that the engine uses (they have no files here).
            for (const char* group : {"FIELDS", "BATTLE", "WORLD", "FIELD_MODELS", "BATTLE_MODELS", "WORLD_MODELS", "IMAGES", "FONTS"})
                Ogre::ResourceGroupManager::getSingleton().createResourceGroup(group);
            // The render system gives the capabilities of the "graphics card", and the classes that make textures or
            // render targets ask for them.
            render_system.reset(new NullRenderSystem());
            render_system->useCustomRenderSystemCapabilities(render_system->createRenderSystemCapabilities());
            Ogre::Root::getSingleton().setRenderSystem(render_system.get());
            textures.reset(new StubTextureManager());
            // The font that the debug drawing needs: an image font that points to a texture without pixels.
            fonts.reset(new Ogre::FontManager());
            Ogre::ResourceGroupManager::getSingleton().createResourceGroup("SYSTEM");
            Ogre::FontPtr font = Ogre::FontManager::getSingleton().create("CourierNew", "SYSTEM");
            font->setType(Ogre::FT_IMAGE);
            font->setSource("system/blank.png");
            font->setGlyphTexCoords('A', 0, 0, 1, 1, 1);
            // The texture that the 2D background points its tiles to until it has an image.
            Ogre::TextureManager::getSingleton().create("system/blank.png", "FIELDS");
            // The materials that the entities use for their debug lines, that the game gets from its files.
            for (const char* name : {"entity/direction", "entity/solid_collision", "entity/talk_collision"})
                Ogre::MaterialManager::getSingleton().create(name, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
            // The engine puts a grid and some axes in the scene: any mesh will do for them.
            MakeMesh("grid.mesh");
            MakeMesh("axis.mesh");
            // A model for the entities of the tests, in the groups where the engine looks for them.
            for (const char* group : {"FIELD_MODELS", "BATTLE_MODELS", "WORLD_MODELS"}) MakeMesh("model.mesh", group);
        }

        ~Context(){
            if (root != nullptr) Ogre::Root::getSingleton().destroySceneManager(scene);
        }

        // A mesh of one line, with the name that the engine asks for.
        static void MakeMesh(const std::string& name, const std::string& group = Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME){
            Ogre::ManualObject object("maker_" + group + name);
            object.begin("BaseWhite", Ogre::RenderOperation::OT_LINE_LIST);
            object.position(0, 0, 0);
            object.position(1, 0, 0);
            object.index(0);
            object.index(1);
            object.end();
            object.convertToMesh(name, group);
        }
    };

    /**
     * The one scene of the tests. It is never destroyed: the singletons of the engine are gone before Ogre could shut
     * down, and the shutdown would use them.
     */
    inline Context& Get(){
        static Context* context = new Context();
        return *context;
    }

}
