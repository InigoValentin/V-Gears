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

#include <OgreCamera.h>
#include <OgreSingleton.h>
#include "engine/Event.h"
#include "engine/Manager.h"

/**
 * The camera manager.
 */
class CameraManager : public Manager, public Ogre::Singleton<CameraManager>{

    public:

        /**
         * Constructor.
         *
         * Initializes the camera with default parameters attached to the root scene
         * manager.
         */
        CameraManager();

        /**
         * Destructor.
         */
        virtual ~CameraManager();

        /**
         * Handles camera actions.
         *
         * Handles the scene manager camera actions based on events.
         *
         * @param[in] event Event that triggers the camera action.
         */
        void Input(const VGears::Event& event) override;

        /**
         * Handles camera actions.
         *
         * Handles the scene manager camera actions based on events.
         *
         * @param[in] event Event that triggers the camera action.
         * @param[in] time_since_last_frame For speed calculation.
         */
        void Input(const VGears::Event& event , Ogre::Real time_since_last_frame);

        /**
         * Trigered when the window is resized.
         *
         * Fits the viewport to the largest centered 4:3 area of the window and resets the aspect
         * ratio.
         */
        void OnResize() override;

        /**
         * Updates debug information.
         */
        void UpdateDebug() override;

        /**
         * Clears all field information in the camera manager.
         */
        void ClearField() override;

        /**
         * Clears all battle information in the camera manager.
         */
        void ClearBattle() override;

        /**
         * Clears all world map information in the camera manager.
         */
        void ClearWorld() override;

        /**
         * Enables or disables the free camera.
         *
         * A free camera moves depending on player input, not according to a
         * script. For example, a camera following the PC is a free camera.
         *
         * @param[in] enable True to enable free camera, false to disable it.
         */
        void SetCameraFree(const bool enable);

        /**
         * Checks if the camera is free.
         *
         * @return True if it is.
         */
        bool IsCameraFree() const{return camera_free_;}

        /**
         * Sets the camera properties.
         *
         * @param[in] position Camera coordinates.
         * @param[in] orientation Camera rotation, in quaternion format.
         * @param[in] fov Field of view, in radians.
         */
        void Set2DCamera(
          const Ogre::Vector3 position, const Ogre::Quaternion orientation,
          const Ogre::Radian fov
        );

        /**
         * Places the camera where the camera of a movie is, to draw the models over it. The field
         * camera is kept, and the scroll of the background doesn't move the camera until
         * {@see EndMovieCamera}.
         *
         * @param[in] position Camera coordinates.
         * @param[in] orientation Camera rotation.
         * @param[in] fov Vertical field of view.
         * @param[in] offset Offset of the centre of the projection, in pixels of the 320x240 screen
         * of the original game (the scroll of the field is the same, in the opposite direction in x).
         */
        void SetMovieCamera(
          const Ogre::Vector3& position, const Ogre::Quaternion& orientation, const Ogre::Radian& fov,
          const Ogre::Vector2& offset = Ogre::Vector2::ZERO
        );

        /**
         * Puts the camera of the field back, with its scroll.
         */
        void EndMovieCamera();

        /**
         * Starts the battle camera
         *
         * Saves the position and orientation of the current camera to return once the battle is
         * over.
         *
         * @param[in] position Initial position of the battle camera.
         * @param[in] orientation Initial orientation of the battle camera. It indicates the point
         * the camera will look at.
         */
        void StartBattleCamera(const Ogre::Vector3 position, const Ogre::Vector3 orientation);

        /**
         * Ends the battle camera
         *
         * Returns the camera to the state it was when {@see StartBattleCamera} was called.
         */
        void EndBattleCamera();

        /**
         * Sets the camera scroll.
         *
         * Moves the camera to the desired position. If the camera is in free
         * mode, it sets the position, but it won't actually move the camera.
         *
         * @param[in] position Position to scroll the camera to.
         */
        void Set2DScroll(const Ogre::Vector2& position);

        /**
         * Retrieves the camera position.
         *
         * @return The camera current position, relative to absolute origin.
         */
        const Ogre::Vector2& Get2DScroll() const;

        /**
         * Moves the frustum of the camera to show the background scrolled to a position.
         *
         * @param[in] position Scroll, in pixels of the viewport.
         */
        void ApplyScroll(const Ogre::Vector2& position);

        /**
         * Calculates the position of a point in screen.
         *
         * The calculation is done using A map position and the camera scroll.
         *
         * @param[in] point Position of the map to be translated to screen
         * position.
         * @return Position of POINT in screen coordinates.
         */
        const Ogre::Vector3 ProjectPointToScreen(const Ogre::Vector3& point);

        /**
         * Sets the battle camera, like {@see SetBattleCameraUpright}.
         *
         * Unlike {@see StartBattleCamera}, it doesn't save the state of the field camera, so it
         * can be used to change the camera during a battle.
         *
         * @param[in] position Camera position.
         * @param[in] orientation Point the camera looks at.
         */
        void SetBattleCamera(const Ogre::Vector3 position, const Ogre::Vector3 orientation);

        /**
         * Sets the battle camera, always with the Z axis of the scene pointing up, and the field of view of the
         * projection distance of the battle (see {@see SetBattleProjection}).
         *
         * @param[in] position Camera position.
         * @param[in] look_at Point the camera looks at.
         */
        void SetBattleCameraUpright(const Ogre::Vector3 position, const Ogre::Vector3 look_at);

        /**
         * Gets where the camera is and its directions in the scene, for the things that face it.
         *
         * Called from scripts.
         *
         * @return X, Y and Z of the position, of the direction to the right of the screen and of the direction to
         * the top of it. All zeros if there is no camera.
         */
        std::tuple<float, float, float, float, float, float, float, float, float> ScriptGetView();

        /**
         * Sets the projection distance of the battle camera: the H of the PlayStation, for a screen 240 high. The
         * battle starts with 512, and some effects change it (the summons zoom with it).
         *
         * Called from scripts.
         *
         * @param[in] distance The projection distance. Values below 1 are taken as 1.
         */
        void SetBattleProjection(const float distance);

        /**
         * The projection distance that the battles start with, 0x200 in ff7.exe (0x429ACB).
         */
        static const float DEFAULT_BATTLE_PROJECTION;

        /**
         * Projects a point of the scene into the coordinates of the UI.
         *
         * To be called from Lua scripts. UI units are the ones used by the UI widgets: 720 units
         * are the height of the screen, with the origin at the top left corner.
         *
         * @param[in] x X coordinate of the point.
         * @param[in] y Y coordinate of the point.
         * @param[in] z Z coordinate of the point.
         * @return X and Y in UI units, and the depth of the point (negative if it's behind the
         * camera).
         */
        std::tuple<float, float, float> ScriptProjectToUi(const float x, const float y, const float z);

        /**
         * Retrieves the camera.
         *
         * @return The current camera.
         */
        Ogre::Camera* GetCurrentCamera();

        /**
         * Retrieves the viewport.
         *
         * @return The camera viewport.
         */
        Ogre::Viewport* getViewport();

        /**
         * Sets the camera position and orientation.
         *
         * It's only meand to be used for 3D cameras (battle, world map...), and using it while on
         * a field can have unexpected results.
         *
         * @param[in] x X coordinate for the camera position.
         * @param[in] y Y coordinate for the camera position.
         * @param[in] z Z coordinate for the camera position.
         * @param[in] d_x X coordinate of the point the camera looks at.
         * @param[in] d_y Y coordinate of the point the camera looks at.
         * @param[in] d_z Z coordinate of the point the camera looks at.
         */
        void ScriptSetCamera(
          const int x, const int y, const int z, const int d_x, const int d_y, const int d_z
        );

    private:

        /**
         * Initializes the camera parameters.
         *
         * Must be called on construction.
         */
        void InitCommands();

        /**
         * Updates while the camera is in the field.
         */
        void UpdateField() override;

        /**
         * Updates while the camera is in battle.
         */
        void UpdateBattle() override;

        /**
         * Updates while the camera is in the world map.
         */
        void UpdateWorld() override;

        /**
         * The camera.
         */
        Ogre::Camera *camera_;

        /**
         * Places the game viewport in the largest centered 4:3 area of the window. The rest of
         * the window is left black (pillarbox or letterbox).
         */
        void FitViewport();

        /**
         * The viewport. It only covers the 4:3 area of the window.
         */
        Ogre::Viewport *viewport_;

        /**
         * Full window viewport that only clears the window to black, so the bars around the game
         * viewport are never left with old content. It uses a camera of its own scene manager, so
         * the render queue listeners of the game do not draw in it.
         */
        Ogre::Viewport *bars_viewport_;

        /**
         * The initial position of the camera, saved when created.
         */
        Ogre::Vector3 position_initial_;

        /**
         * The initial orientation of the camera, saved when created.
         */
        Ogre::Quaternion orientation_initial_;

        /**
         * A backup of the field or world camera position for when the battle camera is activated.
         */
        Ogre::Vector3 position_backup_;

        /**
         * Field of view of the camera before a battle, restored when the battle ends.
         */
        Ogre::Radian fov_backup_;

        /**
         * The projection distance of the battle camera, see {@see SetBattleProjection}.
         */
        float battle_projection_ = DEFAULT_BATTLE_PROJECTION;

        /**
         * A backup of the field or world camera orientation for when the battle camera is active.
         */
        Ogre::Quaternion orientation_backup_;

        /**
         * Flag to indicate a free camera.
         *
         * A free camera moves depending on player input, not according to a
         * script. For example, a camera following the PC is a free camera.
         */
        bool camera_free_;

        /**
         * Turns the free camera around the player.
         *
         * @param[in] angle Angle to turn, positive as R1 in the world map.
         */
        void OrbitFreeCamera(const Ogre::Radian& angle);

        /**
         * Position of the root node of the scene, that the free camera moves, when created.
         */
        Ogre::Vector3 root_position_initial_;

        /**
         * Orientation of the root node of the scene when created.
         */
        Ogre::Quaternion root_orientation_initial_;

        /**
         * Flag to indicate the free camera has rotated.
         */
        bool camera_free_rotate_;

        /**
         * Camera position.
         */
        Ogre::Vector3 d2_position_;

        /**
         * Camera orientation.
         */
        Ogre::Quaternion d2_orientation_;

        /**
         * The field of view.
         */
        Ogre::Radian d2_fov_;

        /**
         * The camera scroll.
         */
        Ogre::Vector2 d2_scroll_;

        /**
         * Whether the camera is the one of a movie.
         */
        bool movie_camera_ = false;
};

