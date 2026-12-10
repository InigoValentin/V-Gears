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

#ifndef VGEARS_ANDROID_TOUCH_CONTROLS_H
#define VGEARS_ANDROID_TOUCH_CONTROLS_H

#ifdef __ANDROID__

#include <map>
#include <vector>
#include <android/input.h>
#include <OgreHardwareVertexBuffer.h>
#include <OgreMaterial.h>
#include <OgreRenderOperation.h>
#include <OgreRenderTargetListener.h>
#include <OgreRenderWindow.h>
#include <OgreVector2.h>
#include <OgreColourValue.h>
#include <OIS/OISKeyboard.h>

namespace VGears{

    /**
     * Controls on the touch screen: a stick that appears where the left thumb touches, buttons for the actions of
     * the game, shoulder buttons, start and select.
     *
     * They press and release the keys the game is controlled with, through the Android input of the engine, and are
     * drawn over the whole window after the game, with the shaders of QuadShaders. The buttons use the symbols of the
     * original controller: cross to confirm, circle to cancel, triangle for the menu and square for the extra action.
     */
    class AndroidTouchControls : public Ogre::RenderTargetListener{

        public:

            /**
             * Constructor.
             *
             * @param window The render window that the controls are drawn in and that sizes their places.
             */
            explicit AndroidTouchControls(Ogre::RenderWindow* window);

            ~AndroidTouchControls();

            /**
             * Reads a touch event.
             *
             * @param event A motion event of a touch screen.
             * @return True if it is for the controls.
             */
            bool HandleTouch(AInputEvent* event);

            /**
             * Releases every key, as when the app goes to the background.
             */
            void ReleaseAll();

            /**
             * Shows or hides the controls (they are hidden when a gamepad is used). Hidden ones don't react.
             *
             * @param visible True to show them.
             */
            void SetVisible(bool visible);

            void postViewportUpdate(const Ogre::RenderTargetViewportEvent& event) override;

        private:

            enum Symbol{CROSS, CIRCLE, TRIANGLE, SQUARE, RUN, LEFT_SHOULDER, RIGHT_SHOULDER, START, SELECT, DEBUG};

            struct Control{
                Symbol symbol;
                // The game event the control does, as bound by the configuration (which can change the keys).
                const char* event;
                // Used when the event has no key.
                OIS::KeyCode default_key;
                // The key that was pressed, released when the control is.
                OIS::KeyCode key = OIS::KC_UNASSIGNED;
                Ogre::ColourValue colour;
                // The side bar of the window (the black space next to the 4:3 area of the game) it is in: -1 left, 1 right.
                int side = 1;
                // In units of the height of the window: the distance to the middle of the bar, to the right, and the
                // distance to the top.
                Ogre::Vector2 place;
                // Radius, in units of the height of the window.
                float radius;
                // The letter written on the button, null if it has none.
                const char* letter = nullptr;
                bool pressed = false;
            };

            /**
             * A button of the panel of debug keys, named by what it does.
             */
            struct DebugCell{
                /// 0 for F1..F9, 1 for Shift + F, 2 for Ctrl + Shift + F.
                int row;
                /// 0 to 8: the number of the F key that does it, minus one.
                int column;
                /// Name shown on it, never null.
                const char* label;
                /// Position of the centre in pixels, and half of its width and height.
                Ogre::Vector2 centre;
                Ogre::Vector2 half;
            };

            /**
             * A key of the keyboard drawn while the console is open (the keyboard of Android can't be used: the app has no
             * Java code to give it a text input).
             */
            struct KeyboardKey{
                enum Kind{CHARACTER, SHIFT, MODE, CODE};
                const char* label;
                Kind kind;
                // The characters it writes, without and with shift (the same for the symbols).
                char lower;
                char upper;
                // The key it presses, for CODE.
                OIS::KeyCode code;
                // Width, relative to the other keys of its row.
                float weight;
                // Position of the centre in pixels, and half of its width and height.
                Ogre::Vector2 centre;
                Ogre::Vector2 half;
            };

            /**
             * The keys of the keyboard, with their places, for the layer shown now.
             */
            std::vector<KeyboardKey> KeyboardKeys() const;

            /**
             * True while the console is open, which is when the keyboard is shown.
             */
            bool KeyboardOpen() const;

            void DrawKeyboard();

            void PointerDown(int id, const Ogre::Vector2& position);

            void PointerMove(int id, const Ogre::Vector2& position);

            void PointerUp(int id);

            void UpdateStick(const Ogre::Vector2& position);

            void ReleaseStick();

            /**
             * The key the game has for an event (the first one, if it has several).
             *
             * @param event Name of the game event, like CONFIRM.
             * @param default_key Key to use if the event has none.
             */
            static OIS::KeyCode KeyFor(const char* event, OIS::KeyCode default_key);

            void SetKey(const char* event, OIS::KeyCode default_key, bool pressed, bool& state, OIS::KeyCode& key);

            /**
             * Position in pixels of a place of a control.
             */
            Ogre::Vector2 Place(const Control& control) const;

            /**
             * Width in pixels of each of the black bars at the sides of the 4:3 area of the game, where the controls are.
             */
            float BarWidth() const;

            /**
             * Reduction of the controls when the bars are narrower than the ones of a 19:9 screen, so they fit.
             */
            float Scale() const;

            /**
             * Checks if a point touches a control. Buttons are round; the shoulder, start and select ones are bars.
             */
            bool Hits(const Control& control, const Ogre::Vector2& position) const;

            Ogre::Vector2 StickRest() const;

            // Writing of the shapes. Coordinates in pixels.
            void Quad(
              const Ogre::Vector2& a, const Ogre::Vector2& b, const Ogre::Vector2& c, const Ogre::Vector2& d,
              const Ogre::ColourValue& colour
            );

            void Line(
              const Ogre::Vector2& from, const Ogre::Vector2& to, float thickness, const Ogre::ColourValue& colour
            );

            void Disc(const Ogre::Vector2& centre, float radius, const Ogre::ColourValue& colour);

            void Ring(const Ogre::Vector2& centre, float radius, float thickness, const Ogre::ColourValue& colour);

            void DrawControl(const Control& control);

            /**
             * The cells of the panel of debug keys that are shown now. The ones of the third row depend on the module
             * that is running.
             */
            std::vector<DebugCell> DebugCells() const;

            /**
             * Presses and releases a debug key, with the modifiers of its row.
             */
            void PressDebugKey(int row, int column);

            void DrawDebugPanel();

            /**
             * Draws a text with a bitmap font.
             *
             * @param text Letters, digits, + and -.
             * @param centre Centre of the text in pixels.
             * @param scale Pixels of each dot of the font.
             */
            void Text(const char* text, const Ogre::Vector2& centre, float scale, const Ogre::ColourValue& colour);

            void Draw();

            Ogre::RenderWindow* window_;

            bool visible_ = true;

            std::vector<Control> controls_;

            // Pointer id to the index of the control it presses.
            std::map<int, int> pointer_control_;

            // True while the panel of debug keys is shown.
            bool debug_open_ = false;

            // The keyboard: the next letter is a capital, the layer of symbols is shown.
            bool shift_ = false;
            bool symbols_ = false;

            // Pointer id to the key of the keyboard it presses (the index in KeyboardKeys), to show it pressed, and to
            // the key it holds (the ones that repeat), to release it.
            std::map<int, int> pointer_keyboard_;
            std::map<int, OIS::KeyCode> pointer_held_;

            // Pointer id to the cell of the debug panel it presses (row * 9 + column), only to show it pressed.
            std::map<int, int> pointer_debug_;

            // The pointer that moves the stick, -1 if none.
            int stick_pointer_ = -1;

            Ogre::Vector2 stick_origin_ = Ogre::Vector2::ZERO;

            Ogre::Vector2 stick_position_ = Ogre::Vector2::ZERO;

            bool up_ = false, down_ = false, left_ = false, right_ = false;

            OIS::KeyCode up_key_ = OIS::KC_UNASSIGNED, down_key_ = OIS::KC_UNASSIGNED;

            OIS::KeyCode left_key_ = OIS::KC_UNASSIGNED, right_key_ = OIS::KC_UNASSIGNED;

            Ogre::RenderOperation operation_;

            Ogre::HardwareVertexBufferSharedPtr buffer_;

            Ogre::MaterialPtr material_;

            // Floats written in the current frame.
            std::vector<float> vertices_;
    };
}

#endif

#endif
