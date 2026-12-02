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

#include <OgreRenderSystem.h>
#include <OgreRenderSystemCapabilities.h>
#include <OgreRenderWindow.h>

/**
 * A render system that draws nothing, so that the classes that ask Ogre for its render system (to make textures, for
 * example) can be tested without a window or a graphics card.
 */
class NullRenderSystem : public Ogre::RenderSystem{

    public:

        // The parameters of the fixed function that the widgets set to draw.
        NullRenderSystem(){initFixedFunctionParams();}

        const Ogre::String& getName() const override{static const Ogre::String name("Null"); return name;}

        void setConfigOption(const Ogre::String&, const Ogre::String&) override{}

        Ogre::HardwareOcclusionQuery* createHardwareOcclusionQuery() override{return nullptr;}

        Ogre::String validateConfigOptions() override{return "";}

        Ogre::RenderSystemCapabilities* createRenderSystemCapabilities() const override{
            Ogre::RenderSystemCapabilities* caps = new Ogre::RenderSystemCapabilities();
            caps->setRenderSystemName("Null");
            caps->setCategoryRelevant(Ogre::CAPS_CATEGORY_COMMON, true);
            caps->setNumTextureUnits(8);
            caps->setNumMultiRenderTargets(1);
            caps->setCapability(Ogre::RSC_HWSTENCIL);
            caps->setCapability(Ogre::RSC_FIXED_FUNCTION);
            return caps;
        }

        Ogre::MultiRenderTarget* createMultiRenderTarget(const Ogre::String&) override{return nullptr;}

        void _setSampler(size_t, Ogre::Sampler&) override{}

        void _setTexture(size_t, bool, const Ogre::TexturePtr&) override{}

        void setColourBlendState(const Ogre::ColourBlendState&) override{}

        void _setAlphaRejectSettings(Ogre::CompareFunction, unsigned char, bool) override{}

        Ogre::DepthBuffer* _createDepthBufferFor(Ogre::RenderTarget*) override{return nullptr;}

        void _endFrame() override{}

        void _setViewport(Ogre::Viewport*) override{}

        void _setCullingMode(Ogre::CullingMode) override{}

        void _setDepthBufferParams(bool, bool, Ogre::CompareFunction) override{}

        void _setDepthBias(float, float) override{}

        void _convertProjectionMatrix(const Ogre::Matrix4& matrix, Ogre::Matrix4& dest, bool) override{dest = matrix;}

        void _setPolygonMode(Ogre::PolygonMode) override{}

        void setStencilCheckEnabled(bool) override{}

        void setStencilBufferParams(
          Ogre::CompareFunction, Ogre::uint32, Ogre::uint32, Ogre::uint32, Ogre::StencilOperation,
          Ogre::StencilOperation, Ogre::StencilOperation, bool, bool
        ) override{}

        void bindGpuProgramParameters(Ogre::GpuProgramType, const Ogre::GpuProgramParametersPtr&, Ogre::uint16) override{}

        void setScissorTest(bool, const Ogre::Rect&) override{}

        void clearFrameBuffer(unsigned int, const Ogre::ColourValue&, Ogre::Real, unsigned short) override{}

        Ogre::Real getHorizontalTexelOffset() override{return 0;}

        Ogre::Real getVerticalTexelOffset() override{return 0;}

        Ogre::Real getMinimumDepthInputValue() override{return -1;}

        Ogre::Real getMaximumDepthInputValue() override{return 1;}

        void _setRenderTarget(Ogre::RenderTarget* target) override{mActiveRenderTarget = target;}

        void beginProfileEvent(const Ogre::String&) override{}

        void endProfileEvent() override{}

        void markProfileEvent(const Ogre::String&) override{}

        void initialiseFromRenderSystemCapabilities(Ogre::RenderSystemCapabilities*, Ogre::RenderTarget*) override{}
};
