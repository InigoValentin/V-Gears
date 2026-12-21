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

#include <OgreQuaternion.h>
#include <Ogre.h>
#include "common/Resource.h"
#include "formats/field/Tile.h"

namespace VGears{

    /**
     * Handles 2D background files
     *
     * @todo What's the difference with BackgroundFile.h?
     */
    class Background2DFile : public Resource{
        public:

            /**
             * Constructor.
             *
             * @param[in] creator Pointer to the ResourceManager that is creating this resource.
             * @param[in] name The unique name of the resource.
             * @param[in] handle @todo Understand and document.
             * @param[in] group The name of the resource group to which this resource belong.
             * @param[in] is_manual True if the resource is manually loaded, false otherwise.
             * @param[in] loader Pointer to a ManualResourceLoader implementation which will be
             * called when the Resource wishes to load (should be supplied if is_manual is set to
             * true). It can be null, but the Resource will never be able to reload if anything
             * ever causes it to unload. Therefore provision of a proper ManualResourceLoader
             * instance is strongly recommended.
             */
            Background2DFile(
              Ogre::ResourceManager* creator, const String &name, Ogre::ResourceHandle handle,
              const String& group, bool is_manual = false,
              Ogre::ManualResourceLoader* loader = nullptr
            );

            /**
            * Destructor.
            */
            virtual ~Background2DFile();

            /**
             * The type of resource.
             */
            static const String RESOURCE_TYPE;

            typedef std::vector<Tile> TileList;

            /**
             * Sets the texture name.
             *
             * @param[in] texture_name The name of the texture.
             */
            virtual void SetTextureName(const String &texture_name);

            /**
             * Retrieves the texture name.
             *
             * @return The texture name.
             */
            virtual String GetTextureName() const;

            /**
             * Sets the name of the file with the palettes that scripts animate (optional).
             *
             * @param[in] palette_name The resource name of the palette file, or empty.
             */
            virtual void SetPaletteName(const String &palette_name);

            /**
             * Retrieves the name of the palette file.
             *
             * @return The resource name of the palette file, or empty if there is none.
             */
            virtual String GetPaletteName() const;

            /**
             * Sets the background range.
             *
             * @param[in] range Range vector.
             * @todo What is this range?
             */
            virtual void SetRange(const Ogre::Vector4& range);

            /**
             * Retrieves the background range.
             *
             * @return 4-dimensional vector with the background range.
             * @todo What is this range?
             */
            virtual Ogre::Vector4 GetRange() const;

            /**
             * Sets the background clip.
             *
             * @param[in] clip Clip vector.
             * @todo What is this clip?
             */
            virtual void SetClip(const Ogre::Vector2& clip);

            /**
             * Retrieves the background clip.
             *
             * @return 4-dimensional vector with the background clip.
             * @todo What is this clip?
             */
            virtual Ogre::Vector2 GetClip() const;

            /**
             * Sets the background position.
             *
             * @param[in] position Position vector.
             */
            virtual void SetPosition(const Ogre::Vector3 &position);

            /**
             * Retrieves the background clip.
             *
             * @return 4-dimensional vector with the background clip.
             * @todo What is this clip?
             */
            virtual Ogre::Vector3 GetPosition() const;

            /**
             * Sets the background orientation.
             *
             * @param[in] orientation The new orientation.
             */
            virtual void SetOrientation(const Ogre::Quaternion &orientation);

            /**
             * Retrieves the background orientation.
             *
             * @return The background orientation quaternion.
             */
            virtual Ogre::Quaternion GetOrientation() const;

            /**
             * Sets the background field of view.
             *
             * @param[in] fov Field of view angle.
             */
            virtual void SetFov(const Ogre::Radian &fov);

            /**
             * Retrieves the background field of view.
             *
             * @return The field of view angle.
             */
            virtual Ogre::Radian GetFov() const;

            /**
             * Sets the scale of the depths of the tiles: the field scale they were divided by.
             *
             * @param[in] depth_scale The scale, 1 when the depths are not scaled.
             */
            virtual void SetDepthScale(const Ogre::Real depth_scale);

            /**
             * Retrieves the scale of the depths of the tiles.
             *
             * @return The scale the depths were divided by.
             */
            virtual Ogre::Real GetDepthScale() const;

            /**
             * Sets the height over the followed entity of the point the screen scrolls to, in engine units.
             *
             * @param[in] focus_height The height.
             */
            virtual void SetFocusHeight(const Ogre::Real focus_height);

            /**
             * Retrieves the height over the followed entity of the point the screen scrolls to.
             *
             * @return The height, in engine units. 0 if the screen scrolls to the feet of the entity.
             */
            virtual Ogre::Real GetFocusHeight() const;

            /**
             * Sets the diagonal of the range that the screen follows when it scrolls to the player.
             *
             * @param[in] diagonal 0 for none, 1 from the top left to the bottom right, 2 from the top right to the
             * bottom left.
             */
            virtual void SetScrollDiagonal(const int diagonal);

            /**
             * Retrieves the diagonal of the range that the screen follows.
             *
             * @return 0 if the screen is free within the range, 1 or 2.
             */
            virtual int GetScrollDiagonal() const;

            /**
             * Sets the size of the background layers 2 and 3, which repeat with it: width and
             * height of the layer 2, then of the layer 3, in pixels of the virtual screen. 0 when
             * they don't repeat.
             *
             * @param[in] size The sizes.
             */
            virtual void SetLayerSize(const Ogre::Vector4& size){layer_size_ = size;}

            /**
             * Retrieves the size of the background layers 2 and 3.
             *
             * @return The sizes (X and Y of the layer 2, then of the layer 3).
             */
            virtual const Ogre::Vector4& GetLayerSize() const{return layer_size_;}

            /**
             * Sets the scroll the background layers 2 and 3 start with, in pixels of the virtual
             * screen.
             *
             * @param[in] scroll The scrolls (X and Y of the layer 2, then of the layer 3).
             */
            virtual void SetLayerScroll(const Ogre::Vector4& scroll){layer_scroll_ = scroll;}

            /**
             * Retrieves the scroll the background layers 2 and 3 start with.
             *
             * @return The scrolls (X and Y of the layer 2, then of the layer 3).
             */
            virtual const Ogre::Vector4& GetLayerScroll() const{return layer_scroll_;}

            /**
             * Sets how much the background layers 2 and 3 move with the camera: 1 is as much as
             * the camera, 0 not at all.
             *
             * @param[in] parallax The factors (X and Y of the layer 2, then of the layer 3).
             */
            virtual void SetLayerParallax(const Ogre::Vector4& parallax){layer_parallax_ = parallax;}

            /**
             * Retrieves how much the background layers 2 and 3 move with the camera.
             *
             * @return The factors (X and Y of the layer 2, then of the layer 3).
             */
            virtual const Ogre::Vector4& GetLayerParallax() const{return layer_parallax_;}

            /**
             * Retrieves the list of tiles.
             */
            virtual TileList& GetTiles();

        protected:

            /**
             * Loads the file.
             */
            virtual void loadImpl() override;

            /**
             * Unloads the file.
             */
            virtual void unloadImpl() override;

            /**
             * Calculates the size of the background.
             *
             * @return The size of the background.
             * @todo Units?
             */
            virtual size_t calculateSize() const override;

        private:

            /**
             * The texture name.
             */
            String texture_name_;

            /**
             * The name of the palette file, empty if there is none.
             */
            String palette_name_;

            /**
             * The background clip.
             */
            Ogre::Vector2 clip_;

            /**
             * The background range.
             */
            Ogre::Vector4 range_;

            /**
             * The background position.
             */
            Ogre::Vector3 position_;

            /**
             * The background orientation.
             */
            Ogre::Quaternion orientation_;

            /**
             * The background field of view.
             */
            Ogre::Radian fov_;

            /// The field scale the depths of the tiles were divided by.
            Ogre::Real depth_scale_ = 1;

            /**
             * The height over the followed entity of the point the screen scrolls to.
             */
            Ogre::Real focus_height_ = 0;

            /**
             * The diagonal of the range that the screen follows: 0 none, 1 or 2.
             */
            int scroll_diagonal_ = 0;

            /// The size of the background layers 2 and 3, 0 when they don't repeat.
            Ogre::Vector4 layer_size_ = Ogre::Vector4::ZERO;

            /// The scroll the background layers 2 and 3 start with.
            Ogre::Vector4 layer_scroll_ = Ogre::Vector4::ZERO;

            /// How much the background layers 2 and 3 move with the camera.
            Ogre::Vector4 layer_parallax_ = Ogre::Vector4(1, 1, 1, 1);

            /**
             * The list of tiles.
             */
            TileList tiles_;
    };

    typedef Ogre::SharedPtr<Background2DFile> Background2DFilePtr;
}
