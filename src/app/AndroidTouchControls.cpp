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

#include <algorithm>
#include <cmath>
#include <OgreHardwareBufferManager.h>
#include <OgreMaterialManager.h>
#include <OgreRoot.h>
#include <OgreTechnique.h>
#include <OgreVertexIndexData.h>
#include <OgreViewport.h>
#include "app/AndroidTouchControls.h"
#include "engine/ui/Console.h"
#include "common/Utilities.h"
#include "engine/graphics/QuadShaders.h"
#include "engine/entity/EntityManager.h"
#include "engine/input/InputManager.h"
#include "engine/graphics/QuadWriter.h"
#include "OISAndroid.h"

namespace{

    const float PI = 3.14159265f;

    // Vertices that can be drawn in a frame.
    const unsigned int MAX_VERTICES = 40000;

    // Segments of a circle.
    const int SEGMENTS = 28;

    // Radius of the stick, in units of the height of the window.
    const float STICK_RADIUS = 0.13f;

    // Width of a side bar of the window, in units of its height, on a 19:9 screen. The controls are made for it, and
    // are reduced on narrower ones.
    const float REFERENCE_BAR = 0.389f;

    // The stick appears where the thumb touches, in this part of the window (from the left).
    const float STICK_ZONE = 0.42f;

    // Where the stick is shown while it is not used, from the top, in units of the height. It is in the middle of the left bar.
    const float STICK_REST_Y = 0.70f;

    // Part of the radius of the stick the thumb has to move for a direction to be pressed.
    const float STICK_THRESHOLD = 0.35f;

    // The panel of debug keys, in units of the height of the window: size of a cell, the space between cells and rows,
    // and where the rows start (from the top).
    const float DEBUG_CELL_WIDTH = 0.12f;
    const float DEBUG_CELL_HEIGHT = 0.095f;
    const float DEBUG_GAP = 0.008f;
    // Under the notice of the debug keys, which is at the top.
    const float DEBUG_TOP = 0.10f;
    const int DEBUG_COLUMNS = 9;

    // What the keys do, as short names. A null one does nothing. F1 to F9 alone, then with Shift.
    const char* const DEBUG_PLAIN[DEBUG_COLUMNS] = {
      "CONS", "HELP", "SPD+", "SPD-", "PAUS", "ENC", "SHOT", "MENU", "HIDE"
    };
    const char* const DEBUG_SHIFT[DEBUG_COLUMNS] = {
      "FPS", "SCRP", "UI", "BG", "GRID", "WALK", "TRIG", "MSG", "ENT"
    };
    // With Ctrl and Shift, depending on the module (see src/engine/input/DebugKeys.cpp).
    const char* const DEBUG_CONTEXT_FIELD[DEBUG_COLUMNS] = {
      "SAVE", "PHS", nullptr, nullptr, nullptr, nullptr, nullptr, "LVUP", "GIL"
    };
    const char* const DEBUG_CONTEXT_BATTLE[DEBUG_COLUMNS] = {
      "END", "WIN", "HEAL", "INVL", "9999", "CAM", "LMT", "LVUP", "GIL"
    };
    const char* const DEBUG_CONTEXT_WORLD[DEBUG_COLUMNS] = {
      "TERR", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "LVUP", "GIL"
    };

    // A font of 5 by 7 dots, for the letters and digits of the labels. A row of 5 characters per line.
    struct Glyph{
        char character;
        const char* rows[7];
    };
    const Glyph FONT[] = {
      {'A', {".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"}},
      {'B', {"####.", "#...#", "#...#", "####.", "#...#", "#...#", "####."}},
      {'C', {".###.", "#...#", "#....", "#....", "#....", "#...#", ".###."}},
      {'D', {"####.", "#...#", "#...#", "#...#", "#...#", "#...#", "####."}},
      {'E', {"#####", "#....", "#....", "####.", "#....", "#....", "#####"}},
      {'F', {"#####", "#....", "#....", "####.", "#....", "#....", "#...."}},
      {'G', {".###.", "#...#", "#....", "#.###", "#...#", "#...#", ".###."}},
      {'H', {"#...#", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"}},
      {'I', {".###.", "..#..", "..#..", "..#..", "..#..", "..#..", ".###."}},
      {'K', {"#...#", "#..#.", "#.#..", "##...", "#.#..", "#..#.", "#...#"}},
      {'L', {"#....", "#....", "#....", "#....", "#....", "#....", "#####"}},
      {'M', {"#...#", "##.##", "#.#.#", "#.#.#", "#...#", "#...#", "#...#"}},
      {'N', {"#...#", "##..#", "#.#.#", "#..##", "#...#", "#...#", "#...#"}},
      {'O', {".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."}},
      {'P', {"####.", "#...#", "#...#", "####.", "#....", "#....", "#...."}},
      {'R', {"####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#"}},
      {'S', {".####", "#....", "#....", ".###.", "....#", "....#", "####."}},
      {'T', {"#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.."}},
      {'U', {"#...#", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."}},
      {'V', {"#...#", "#...#", "#...#", "#...#", "#...#", ".#.#.", "..#.."}},
      {'W', {"#...#", "#...#", "#...#", "#.#.#", "#.#.#", "##.##", "#...#"}},
      {'0', {".###.", "#...#", "#..##", "#.#.#", "##..#", "#...#", ".###."}},
      {'1', {"..#..", ".##..", "..#..", "..#..", "..#..", "..#..", ".###."}},
      {'2', {".###.", "#...#", "....#", "...#.", "..#..", ".#...", "#####"}},
      {'3', {"#####", "...#.", "..#..", "...#.", "....#", "#...#", ".###."}},
      {'4', {"...#.", "..##.", ".#.#.", "#..#.", "#####", "...#.", "...#."}},
      {'5', {"#####", "#....", "####.", "....#", "....#", "#...#", ".###."}},
      {'6', {"..##.", ".#...", "#....", "####.", "#...#", "#...#", ".###."}},
      {'7', {"#####", "....#", "...#.", "..#..", ".#...", ".#...", ".#..."}},
      {'8', {".###.", "#...#", "#...#", ".###.", "#...#", "#...#", ".###."}},
      {'9', {".###.", "#...#", "#...#", ".####", "....#", "...#.", ".##.."}},
      {'J', {"..###", "...#.", "...#.", "...#.", "...#.", "#..#.", ".##.."}},
      {'Q', {".###.", "#...#", "#...#", "#...#", "#.#.#", "#..#.", ".##.#"}},
      {'X', {"#...#", "#...#", ".#.#.", "..#..", ".#.#.", "#...#", "#...#"}},
      {'Y', {"#...#", "#...#", ".#.#.", "..#..", "..#..", "..#..", "..#.."}},
      {'Z', {"#####", "....#", "...#.", "..#..", ".#...", "#....", "#####"}},
      {'_', {".....", ".....", ".....", ".....", ".....", ".....", "#####"}},
      {'=', {".....", ".....", "#####", ".....", "#####", ".....", "....."}},
      {'(', {"...#.", "..#..", ".#...", ".#...", ".#...", "..#..", "...#."}},
      {')', {".#...", "..#..", "...#.", "...#.", "...#.", "..#..", ".#..."}},
      {'/', {"....#", "....#", "...#.", "..#..", ".#...", "#....", "#...."}},
      {'\\', {"#....", "#....", ".#...", "..#..", "...#.", "....#", "....#"}},
      {';', {".....", "..#..", ".....", ".....", "..#..", "..#..", ".#..."}},
      {':', {".....", "..#..", "..#..", ".....", "..#..", "..#..", "....."}},
      {'\'', {"..#..", "..#..", ".#...", ".....", ".....", ".....", "....."}},
      {'"', {".#.#.", ".#.#.", ".....", ".....", ".....", ".....", "....."}},
      {',', {".....", ".....", ".....", ".....", "..#..", "..#..", ".#..."}},
      {'.', {".....", ".....", ".....", ".....", ".....", "..#..", "..#.."}},
      {'!', {"..#..", "..#..", "..#..", "..#..", "..#..", ".....", "..#.."}},
      {'?', {".###.", "#...#", "....#", "...#.", "..#..", ".....", "..#.."}},
      {'*', {".....", "#.#.#", ".###.", "#####", ".###.", "#.#.#", "....."}},
      {'<', {"...#.", "..#..", ".#...", "#....", ".#...", "..#..", "...#."}},
      {'>', {".#...", "..#..", "...#.", "....#", "...#.", "..#..", ".#..."}},
      {'#', {".#.#.", ".#.#.", "#####", ".#.#.", "#####", ".#.#.", ".#.#."}},
      {'@', {".###.", "#...#", "#.###", "#.#.#", "#.###", "#....", ".####"}},
      {'$', {"..#..", ".####", "#.#..", ".###.", "..#.#", "####.", "..#.."}},
      {'%', {"##..#", "##..#", "...#.", "..#..", ".#...", "#..##", "#..##"}},
      {'^', {"..#..", ".#.#.", "#...#", ".....", ".....", ".....", "....."}},
      {'&', {".##..", "#..#.", "#.#..", ".#...", "#.#.#", "#..#.", ".##.#"}},
      {'~', {".....", ".....", ".#...", "#.#.#", "...#.", ".....", "....."}},
      {'|', {"..#..", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.."}},
      {'[', {".###.", ".#...", ".#...", ".#...", ".#...", ".#...", ".###."}},
      {']', {".###.", "...#.", "...#.", "...#.", "...#.", "...#.", ".###."}},
      {'{', {"..##.", ".#...", ".#...", "#....", ".#...", ".#...", "..##."}},
      {'}', {".##..", "...#.", "...#.", "....#", "...#.", "...#.", ".##.."}},
      {'+', {".....", "..#..", "..#..", "#####", "..#..", "..#..", "....."}},
      {'-', {".....", ".....", ".....", "#####", ".....", ".....", "....."}},
    };

    const float IDLE_ALPHA = 0.38f;
    const float PRESSED_ALPHA = 0.75f;
}

namespace VGears{

    AndroidTouchControls::AndroidTouchControls(Ogre::RenderWindow* window): window_(window){
        // The controls are in the black bars at the sides of the 4:3 area of the game. Left bar: the stick, the left
        // shoulder button and the debug button. Right bar, from the top: the right shoulder button, select and start in a
        // column, run, and the four buttons of the actions in two rows. Buttons are gray, with a letter.
        const Ogre::ColourValue gray(0.82f, 0.82f, 0.82f);
        const float button_radius = 0.062f;
        const float column = 0.085f;
        auto add = [this](
          Symbol symbol, const char* event, OIS::KeyCode key, const Ogre::ColourValue& colour,
          int side, const Ogre::Vector2& place, float radius, const char* letter = nullptr
        ){
            Control control;
            control.symbol = symbol;
            control.event = event;
            control.default_key = key;
            control.colour = colour;
            control.side = side;
            control.place = place;
            control.radius = radius;
            control.letter = letter;
            controls_.push_back(control);
        };
        // The upper row of the buttons is Square (extra) and Triangle (menu), the lower one Cross (action) and Circle (cancel).
        add(SQUARE, "EXTRA", OIS::KC_BACK, gray, 1, Ogre::Vector2(-column, 0.63f), button_radius, "E");
        add(TRIANGLE, "MENU", OIS::KC_M, gray, 1, Ogre::Vector2(column, 0.63f), button_radius, "M");
        add(CROSS, "CONFIRM", OIS::KC_RETURN, gray, 1, Ogre::Vector2(-column, 0.80f), button_radius, "A");
        add(CIRCLE, "CANCEL", OIS::KC_ESCAPE, gray, 1, Ogre::Vector2(column, 0.80f), button_radius, "C");
        add(RUN, "run", OIS::KC_Z, gray, 1, Ogre::Vector2(0, 0.46f), 0.055f);
        // L2 and R2 are on top of L1 and R1, as big, with << and >> in place of the arrow (the world map changes its view
        // with them).
        add(RIGHT_SHOULDER, "R2", OIS::KC_END, gray, 1, Ogre::Vector2(0, 0.07f), 0.09f, ">>");
        add(RIGHT_SHOULDER, "R1", OIS::KC_PGDOWN, gray, 1, Ogre::Vector2(0, 0.175f), 0.09f);
        add(SELECT, "SELECT", OIS::KC_V, gray, 1, Ogre::Vector2(0, 0.27f), 0.045f);
        add(START, "START", OIS::KC_P, gray, 1, Ogre::Vector2(0, 0.35f), 0.045f);
        add(LEFT_SHOULDER, "L2", OIS::KC_HOME, gray, -1, Ogre::Vector2(-0.075f, 0.07f), 0.09f, "<<");
        add(LEFT_SHOULDER, "L1", OIS::KC_PGUP, gray, -1, Ogre::Vector2(-0.075f, 0.175f), 0.09f);
        // Shows or hides the panel of debug keys, next to L1. It has no key.
        add(DEBUG, nullptr, OIS::KC_UNASSIGNED, Ogre::ColourValue(1.0f, 0.75f, 0.3f), -1, Ogre::Vector2(0.13f, 0.07f), 0.045f);

        buffer_ = QuadWriter::CreateBuffer(operation_, MAX_VERTICES);
        operation_.vertexData->vertexCount = 0;
        material_ = Ogre::MaterialManager::getSingleton().create("TouchControls", "General");
        Ogre::Pass* pass = material_->getTechnique(0)->getPass(0);
        QuadShaders::Apply(pass, false);
        pass->setCullingMode(Ogre::CULL_NONE);
        pass->setDepthCheckEnabled(false);
        pass->setDepthWriteEnabled(false);
        pass->setLightingEnabled(false);
        pass->setSceneBlending(Ogre::SBT_TRANSPARENT_ALPHA);
        vertices_.reserve(MAX_VERTICES * QuadWriter::VERTEX_SIZE);
        window_->addListener(this);
    }

    AndroidTouchControls::~AndroidTouchControls(){
        window_->removeListener(this);
        ReleaseAll();
        delete operation_.vertexData;
    }

    float AndroidTouchControls::BarWidth() const{
        const float width = static_cast<float>(window_->getWidth());
        const float height = static_cast<float>(window_->getHeight());
        // The game is shown in a 4:3 area in the middle.
        return std::max(0.0f, (width - height * 4.0f / 3.0f) / 2.0f);
    }

    float AndroidTouchControls::Scale() const{
        const float height = static_cast<float>(window_->getHeight());
        return std::max(0.55f, std::min(1.0f, BarWidth() / (REFERENCE_BAR * height)));
    }

    Ogre::Vector2 AndroidTouchControls::Place(const Control& control) const{
        const float width = static_cast<float>(window_->getWidth());
        const float height = static_cast<float>(window_->getHeight());
        const float bar = std::max(BarWidth(), REFERENCE_BAR * height * 0.55f);
        const float middle = control.side < 0 ? bar / 2.0f : width - bar / 2.0f;
        return Ogre::Vector2(middle + control.place.x * height * Scale(), control.place.y * height);
    }

    bool AndroidTouchControls::Hits(const Control& control, const Ogre::Vector2& position) const{
        const float height = static_cast<float>(window_->getHeight());
        const float radius = control.radius * height * Scale();
        const Ogre::Vector2 offset = position - Place(control);
        switch (control.symbol){
            case LEFT_SHOULDER:
            case RIGHT_SHOULDER:
                return std::fabs(offset.x) <= radius * 1.15f && std::fabs(offset.y) <= radius * 0.7f;
            case START:
            case SELECT:
                return std::fabs(offset.x) <= radius * 1.5f && std::fabs(offset.y) <= radius * 0.85f;
            default:
                return offset.length() <= radius * 1.25f;
        }
    }

    Ogre::Vector2 AndroidTouchControls::StickRest() const{
        const float height = static_cast<float>(window_->getHeight());
        const float bar = std::max(BarWidth(), REFERENCE_BAR * height * 0.55f);
        return Ogre::Vector2(bar / 2.0f, STICK_REST_Y * height);
    }

    void AndroidTouchControls::SetVisible(const bool visible){
        if (!visible) ReleaseAll();
        visible_ = visible;
    }

    OIS::KeyCode AndroidTouchControls::KeyFor(const char* event, const OIS::KeyCode default_key){
        if (InputManager::getSingletonPtr() == nullptr) return default_key;
        std::string keys = InputManager::getSingleton().ScriptGetGameEventKeys(event);
        // Several keys are separated by commas, and the ones of a combination by +. The first one that is alone.
        const OIS::KeyCode key = StringToKey(Ogre::String(keys.substr(0, keys.find_first_of(",+"))));
        return key == OIS::KC_UNASSIGNED ? default_key : key;
    }

    void AndroidTouchControls::SetKey(
      const char* event, const OIS::KeyCode default_key, const bool pressed, bool& state, OIS::KeyCode& key
    ){
        if (state == pressed) return;
        state = pressed;
        // Released with the key it was pressed with, even if the bindings changed in the meantime.
        if (pressed) key = KeyFor(event, default_key);
        AndroidInput::InjectKey(key, pressed);
    }

    void AndroidTouchControls::ReleaseAll(){
        for (Control& control : controls_){
            if (control.pressed && control.symbol != DEBUG) AndroidInput::InjectKey(control.key, false);
            control.pressed = false;
        }
        pointer_control_.clear();
        pointer_debug_.clear();
        pointer_keyboard_.clear();
        for (const auto& held : pointer_held_) AndroidInput::InjectKey(held.second, false);
        pointer_held_.clear();
        ReleaseStick();
    }

    void AndroidTouchControls::ReleaseStick(){
        SetKey("Up", OIS::KC_UP, false, up_, up_key_);
        SetKey("Down", OIS::KC_DOWN, false, down_, down_key_);
        SetKey("Left", OIS::KC_LEFT, false, left_, left_key_);
        SetKey("Right", OIS::KC_RIGHT, false, right_, right_key_);
        stick_pointer_ = -1;
    }

    bool AndroidTouchControls::HandleTouch(AInputEvent* event){
        if (!visible_) return false;
        const int32_t action = AMotionEvent_getAction(event);
        const int32_t masked = action & AMOTION_EVENT_ACTION_MASK;
        const size_t index = (action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK)
          >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
        auto position = [event](const size_t i){
            return Ogre::Vector2(AMotionEvent_getX(event, i), AMotionEvent_getY(event, i));
        };
        switch (masked){
            case AMOTION_EVENT_ACTION_DOWN:
            case AMOTION_EVENT_ACTION_POINTER_DOWN:
                PointerDown(AMotionEvent_getPointerId(event, index), position(index));
                break;
            case AMOTION_EVENT_ACTION_UP:
            case AMOTION_EVENT_ACTION_POINTER_UP:
                PointerUp(AMotionEvent_getPointerId(event, index));
                break;
            case AMOTION_EVENT_ACTION_CANCEL:
                ReleaseAll();
                break;
            case AMOTION_EVENT_ACTION_MOVE:
                for (size_t i = 0; i < AMotionEvent_getPointerCount(event); ++ i)
                    PointerMove(AMotionEvent_getPointerId(event, i), position(i));
                break;
            default:
                break;
        }
        return true;
    }

    void AndroidTouchControls::PointerDown(const int id, const Ogre::Vector2& position){
        const float height = static_cast<float>(window_->getHeight());
        // The keyboard of the console, over everything else.
        if (KeyboardOpen()){
            const std::vector<KeyboardKey> keys = KeyboardKeys();
            for (size_t i = 0; i < keys.size(); ++ i){
                const KeyboardKey& key = keys[i];
                const Ogre::Vector2 offset = position - key.centre;
                if (std::fabs(offset.x) > key.half.x || std::fabs(offset.y) > key.half.y) continue;
                pointer_keyboard_[id] = static_cast<int>(i);
                switch (key.kind){
                    case KeyboardKey::SHIFT: shift_ = !shift_; break;
                    case KeyboardKey::MODE: symbols_ = !symbols_; break;
                    case KeyboardKey::CODE:
                        // Held, so the console repeats it (deleting, moving the cursor).
                        pointer_held_[id] = key.code;
                        AndroidInput::InjectKey(key.code, true);
                        break;
                    case KeyboardKey::CHARACTER:
                        // Pressed and released at once, so several can be pressed together.
                        AndroidInput::InjectKey(OIS::KC_UNASSIGNED, true, static_cast<unsigned char>(shift_ ? key.upper : key.lower));
                        AndroidInput::InjectKey(OIS::KC_UNASSIGNED, false, static_cast<unsigned char>(shift_ ? key.upper : key.lower));
                        shift_ = false;
                        break;
                }
                return;
            }
            // Touches next to the keys do nothing, so the game doesn't move while typing; the buttons still work.
        }
        // The debug keys, over everything else, if their panel is open (it is hidden while the console is).
        if (debug_open_ && !KeyboardOpen()){
            for (const DebugCell& cell : DebugCells()){
                const Ogre::Vector2 offset = position - cell.centre;
                // The gaps between the cells belong to the closest cell, so a touch between two buttons is not lost.
                const float margin = DEBUG_GAP * height / 2.0f;
                if (std::fabs(offset.x) > cell.half.x + margin || std::fabs(offset.y) > cell.half.y + margin) continue;
                pointer_debug_[id] = cell.row * DEBUG_COLUMNS + cell.column;
                PressDebugKey(cell.row, cell.column);
                return;
            }
        }
        // The buttons first.
        for (size_t i = 0; i < controls_.size(); ++ i){
            Control& control = controls_[i];
            if (control.pressed) continue;
            if (!Hits(control, position)) continue;
            control.pressed = true;
            pointer_control_[id] = static_cast<int>(i);
            if (control.symbol == DEBUG){
                debug_open_ = !debug_open_;
                return;
            }
            control.key = KeyFor(control.event, control.default_key);
            AndroidInput::InjectKey(control.key, true);
            return;
        }
        // Then the stick, which appears under the thumb.
        const float width = static_cast<float>(window_->getWidth());
        if (stick_pointer_ < 0 && position.x < width * STICK_ZONE && position.y > height * 0.25f){
            stick_pointer_ = id;
            const float margin = STICK_RADIUS * height * Scale() * 1.1f;
            stick_origin_ = Ogre::Vector2(
              std::max(margin, position.x), std::min(height - margin, std::max(position.y, margin))
            );
            UpdateStick(position);
        }
    }

    void AndroidTouchControls::PointerMove(const int id, const Ogre::Vector2& position){
        if (id == stick_pointer_) UpdateStick(position);
    }

    void AndroidTouchControls::PointerUp(const int id){
        if (id == stick_pointer_) ReleaseStick();
        pointer_debug_.erase(id);
        pointer_keyboard_.erase(id);
        const auto held = pointer_held_.find(id);
        if (held != pointer_held_.end()){
            AndroidInput::InjectKey(held->second, false);
            pointer_held_.erase(held);
        }
        const auto it = pointer_control_.find(id);
        if (it == pointer_control_.end()) return;
        Control& control = controls_[it->second];
        if (control.pressed && control.symbol != DEBUG) AndroidInput::InjectKey(control.key, false);
        control.pressed = false;
        pointer_control_.erase(it);
    }

    void AndroidTouchControls::UpdateStick(const Ogre::Vector2& position){
        const float height = static_cast<float>(window_->getHeight());
        const float radius = STICK_RADIUS * height * Scale();
        Ogre::Vector2 offset = position - stick_origin_;
        const float length = offset.length();
        if (length > radius) offset *= radius / length;
        stick_position_ = stick_origin_ + offset;
        const float limit = radius * STICK_THRESHOLD;
        SetKey("Up", OIS::KC_UP, offset.y < -limit, up_, up_key_);
        SetKey("Down", OIS::KC_DOWN, offset.y > limit, down_, down_key_);
        SetKey("Left", OIS::KC_LEFT, offset.x < -limit, left_, left_key_);
        SetKey("Right", OIS::KC_RIGHT, offset.x > limit, right_, right_key_);
    }

    void AndroidTouchControls::Quad(
      const Ogre::Vector2& a, const Ogre::Vector2& b, const Ogre::Vector2& c, const Ogre::Vector2& d,
      const Ogre::ColourValue& colour
    ){
        if (vertices_.size() / QuadWriter::VERTEX_SIZE + 6 > MAX_VERTICES) return;
        const float width = static_cast<float>(window_->getWidth());
        const float height = static_cast<float>(window_->getHeight());
        const Ogre::Vector2* corners[6] = {&a, &b, &c, &a, &c, &d};
        for (const Ogre::Vector2* corner : corners){
            // From pixels to the coordinates of the screen.
            for (const float value : {
              corner->x / width * 2.0f - 1.0f, 1.0f - corner->y / height * 2.0f, 0.0f,
              colour.r, colour.g, colour.b, colour.a, 0.0f, 0.0f
            }) vertices_.push_back(value);
        }
    }

    void AndroidTouchControls::Line(
      const Ogre::Vector2& from, const Ogre::Vector2& to, const float thickness, const Ogre::ColourValue& colour
    ){
        Ogre::Vector2 direction = to - from;
        direction.normalise();
        const Ogre::Vector2 side(-direction.y * thickness / 2.0f, direction.x * thickness / 2.0f);
        Quad(from + side, to + side, to - side, from - side, colour);
    }

    void AndroidTouchControls::Disc(
      const Ogre::Vector2& centre, const float radius, const Ogre::ColourValue& colour
    ){
        for (int i = 0; i < SEGMENTS; ++ i){
            const float a1 = 2.0f * PI * i / SEGMENTS;
            const float a2 = 2.0f * PI * (i + 1) / SEGMENTS;
            Quad(
              centre, centre + Ogre::Vector2(std::cos(a1), std::sin(a1)) * radius,
              centre + Ogre::Vector2(std::cos(a2), std::sin(a2)) * radius,
              centre + Ogre::Vector2(std::cos(a2), std::sin(a2)) * radius, colour
            );
        }
    }

    void AndroidTouchControls::Ring(
      const Ogre::Vector2& centre, const float radius, const float thickness, const Ogre::ColourValue& colour
    ){
        const float inner = radius - thickness;
        for (int i = 0; i < SEGMENTS; ++ i){
            const float a1 = 2.0f * PI * i / SEGMENTS;
            const float a2 = 2.0f * PI * (i + 1) / SEGMENTS;
            const Ogre::Vector2 d1(std::cos(a1), std::sin(a1));
            const Ogre::Vector2 d2(std::cos(a2), std::sin(a2));
            Quad(centre + d1 * radius, centre + d2 * radius, centre + d2 * inner, centre + d1 * inner, colour);
        }
    }

    void AndroidTouchControls::DrawControl(const Control& control){
        const float height = static_cast<float>(window_->getHeight());
        const Ogre::Vector2 centre = Place(control);
        const float radius = control.radius * height * Scale();
        const float thick = std::max(2.0f, radius * 0.13f);
        const float alpha = control.pressed ? PRESSED_ALPHA : IDLE_ALPHA;
        Ogre::ColourValue colour = control.colour;
        colour.a = alpha;
        Ogre::ColourValue strong = control.colour;
        strong.a = control.pressed ? 1.0f : 0.8f;
        const float g = radius * 0.45f;
        switch (control.symbol){
            case CROSS:
            case CIRCLE:
            case TRIANGLE:
            case SQUARE:
                // A gray ring with the letter of what it does.
                Ring(centre, radius, thick, colour);
                if (control.letter != nullptr) Text(control.letter, centre, radius * 0.95f / 7.0f, strong);
                break;
            case RUN:
                Ring(centre, radius, thick, colour);
                for (const float shift : {-0.35f, 0.25f}){
                    const Ogre::Vector2 tip = centre + Ogre::Vector2((shift + 0.3f) * radius, 0);
                    const Ogre::Vector2 base = centre + Ogre::Vector2(shift * radius, 0);
                    Line(base + Ogre::Vector2(0, -g), tip, thick * 1.3f, strong);
                    Line(base + Ogre::Vector2(0, g), tip, thick * 1.3f, strong);
                }
                break;
            case LEFT_SHOULDER:
            case RIGHT_SHOULDER: {
                // A bar for the button, with a mark that points to its side.
                const float half_width = radius, half_height = radius * 0.5f;
                Ogre::ColourValue fill = colour;
                fill.a = alpha * 0.8f;
                Quad(
                  centre + Ogre::Vector2(-half_width, -half_height), centre + Ogre::Vector2(half_width, -half_height),
                  centre + Ogre::Vector2(half_width, half_height), centre + Ogre::Vector2(-half_width, half_height), fill
                );
                if (control.letter != nullptr){
                    Text(control.letter, centre, std::max(1.0f, std::floor(half_height * 1.2f / 7.0f)), strong);
                    break;
                }
                const float sign = control.symbol == LEFT_SHOULDER ? -1.0f : 1.0f;
                const Ogre::Vector2 tip = centre + Ogre::Vector2(sign * half_height * 0.8f, 0);
                const Ogre::Vector2 base = centre - Ogre::Vector2(sign * half_height * 0.5f, 0);
                Line(base + Ogre::Vector2(0, -half_height * 0.6f), tip, thick, strong);
                Line(base + Ogre::Vector2(0, half_height * 0.6f), tip, thick, strong);
                break;
            }
            case DEBUG:
                Ring(centre, radius, thick, debug_open_ ? strong : colour);
                Text("DBG", centre, std::max(1.0f, std::floor(radius * 1.5f / 17.0f)), strong);
                break;
            case START:
            case SELECT: {
                Ogre::ColourValue fill = colour;
                fill.a = alpha * 0.8f;
                const float half_width = radius * 1.3f, half_height = radius * 0.6f;
                Quad(
                  centre + Ogre::Vector2(-half_width, -half_height), centre + Ogre::Vector2(half_width, -half_height),
                  centre + Ogre::Vector2(half_width, half_height), centre + Ogre::Vector2(-half_width, half_height), fill
                );
                if (control.symbol == START){
                    const Ogre::Vector2 a = centre + Ogre::Vector2(-half_height * 0.5f, -half_height * 0.6f);
                    const Ogre::Vector2 b = centre + Ogre::Vector2(-half_height * 0.5f, half_height * 0.6f);
                    const Ogre::Vector2 c = centre + Ogre::Vector2(half_height * 0.6f, 0);
                    Line(a, b, thick, strong);
                    Line(b, c, thick, strong);
                    Line(c, a, thick, strong);
                }
                else{
                    Line(
                      centre + Ogre::Vector2(-half_height * 0.7f, 0), centre + Ogre::Vector2(half_height * 0.7f, 0),
                      thick * 1.3f, strong
                    );
                }
                break;
            }
        }
    }

    void AndroidTouchControls::Text(
      const char* text, const Ogre::Vector2& centre, const float scale, const Ogre::ColourValue& colour
    ){
        const size_t length = std::char_traits<char>::length(text);
        if (length == 0) return;
        // 5 dots wide and a dot of space between the letters.
        const float width = (length * 6 - 1) * scale;
        const float left = centre.x - width / 2.0f;
        const float top = centre.y - 3.5f * scale;
        for (size_t i = 0; i < length; ++ i){
            const Glyph* glyph = nullptr;
            for (const Glyph& candidate : FONT){
                if (candidate.character == text[i]){
                    glyph = &candidate;
                    break;
                }
            }
            if (glyph == nullptr) continue;
            const float x = left + i * 6 * scale;
            for (int row = 0; row < 7; ++ row){
                // The dots of a row that are together are one rectangle.
                int column = 0;
                while (column < 5){
                    if (glyph->rows[row][column] != '#'){
                        ++ column;
                        continue;
                    }
                    int end = column;
                    while (end < 5 && glyph->rows[row][end] == '#') ++ end;
                    const Ogre::Vector2 a(x + column * scale, top + row * scale);
                    const Ogre::Vector2 b(x + end * scale, top + (row + 1) * scale);
                    Quad(a, Ogre::Vector2(b.x, a.y), b, Ogre::Vector2(a.x, b.y), colour);
                    column = end;
                }
            }
        }
    }

    std::vector<AndroidTouchControls::DebugCell> AndroidTouchControls::DebugCells() const{
        std::vector<DebugCell> cells;
        const float width = static_cast<float>(window_->getWidth());
        const float height = static_cast<float>(window_->getHeight());
        const float cell_width = DEBUG_CELL_WIDTH * height, cell_height = DEBUG_CELL_HEIGHT * height;
        const float gap = DEBUG_GAP * height;
        const EntityManager* entities = EntityManager::getSingletonPtr();
        const char* const* context = DEBUG_CONTEXT_FIELD;
        if (entities != nullptr && entities->IsBattleModule()) context = DEBUG_CONTEXT_BATTLE;
        else if (entities != nullptr && entities->IsWorldModule()) context = DEBUG_CONTEXT_WORLD;
        const char* const* labels[3] = {DEBUG_PLAIN, DEBUG_SHIFT, context};
        for (int row = 0; row < 3; ++ row){
            // Only the actions that exist, together and in the middle. Their column is the number of the key that does them.
            int count = 0;
            for (int column = 0; column < DEBUG_COLUMNS; ++ column) if (labels[row][column] != nullptr) ++ count;
            const float total = count * cell_width + (count - 1) * gap;
            const float y = DEBUG_TOP * height + row * (cell_height + gap) + cell_height / 2.0f;
            int place = 0;
            for (int column = 0; column < DEBUG_COLUMNS; ++ column){
                if (labels[row][column] == nullptr) continue;
                const float x = (width - total) / 2.0f + place * (cell_width + gap) + cell_width / 2.0f;
                cells.push_back({row, column, labels[row][column], Ogre::Vector2(x, y),
                  Ogre::Vector2(cell_width / 2.0f, cell_height / 2.0f)});
                ++ place;
            }
        }
        return cells;
    }

    void AndroidTouchControls::PressDebugKey(const int row, const int column){
        // The keys the debug keys of the engine are made of: the modifiers are pressed before the F key and released after
        // it, in order, and the engine reads them as a keyboard.
        const OIS::KeyCode key = static_cast<OIS::KeyCode>(OIS::KC_F1 + column);
        if (row >= 1) AndroidInput::InjectKey(OIS::KC_LSHIFT, true);
        if (row >= 2) AndroidInput::InjectKey(OIS::KC_LCONTROL, true);
        AndroidInput::InjectKey(key, true);
        AndroidInput::InjectKey(key, false);
        if (row >= 2) AndroidInput::InjectKey(OIS::KC_LCONTROL, false);
        if (row >= 1) AndroidInput::InjectKey(OIS::KC_LSHIFT, false);
    }

    bool AndroidTouchControls::KeyboardOpen() const{
        const Console* console = Console::getSingletonPtr();
        return console != nullptr && console->IsVisible();
    }

    std::vector<AndroidTouchControls::KeyboardKey> AndroidTouchControls::KeyboardKeys() const{
        using Key = KeyboardKey;
        auto ch = [](const char c, const float w = 1.0f){
            return Key{nullptr, Key::CHARACTER, c, c, OIS::KC_UNASSIGNED, w, Ogre::Vector2::ZERO, Ogre::Vector2::ZERO};
        };
        auto code = [](const char* label, const OIS::KeyCode k, const float w){
            return Key{label, Key::CODE, 0, 0, k, w, Ogre::Vector2::ZERO, Ogre::Vector2::ZERO};
        };
        std::vector<std::vector<Key>> rows;
        auto letters = [&ch](const char* text){
            std::vector<Key> row;
            for (const char* c = text; *c != 0; ++ c) row.push_back(ch(*c));
            return row;
        };
        if (!symbols_){
            rows.push_back(letters("1234567890"));
            rows.push_back(letters("qwertyuiop"));
            rows.push_back(letters("asdfghjkl"));
            std::vector<Key> third;
            third.push_back(Key{"SHIFT", Key::SHIFT, 0, 0, OIS::KC_UNASSIGNED, 1.6f, {}, {}});
            for (const char* c = "zxcvbnm"; *c != 0; ++ c) third.push_back(ch(*c));
            third.push_back(code("DEL", OIS::KC_BACK, 1.6f));
            rows.push_back(third);
        }
        else{
            rows.push_back(letters("1234567890"));
            rows.push_back(letters("-_=+()/\\;:"));
            rows.push_back(letters("@$%^&#~|*!"));
            std::vector<Key> fourth = letters("[]{}<>'\",.?");
            fourth.push_back(code("DEL", OIS::KC_BACK, 1.6f));
            rows.push_back(fourth);
        }
        std::vector<Key> last;
        last.push_back(Key{symbols_ ? "ABC" : "123", Key::MODE, 0, 0, OIS::KC_UNASSIGNED, 1.5f, {}, {}});
        last.push_back(code("TAB", OIS::KC_TAB, 1.3f));
        last.push_back(code("<", OIS::KC_LEFT, 1.0f));
        last.push_back(Key{"SPACE", Key::CHARACTER, ' ', ' ', OIS::KC_UNASSIGNED, 3.0f, {}, {}});
        last.push_back(code(">", OIS::KC_RIGHT, 1.0f));
        last.push_back(code("UP", OIS::KC_UP, 1.0f));
        last.push_back(code("DN", OIS::KC_DOWN, 1.0f));
        last.push_back(code("CLOSE", OIS::KC_GRAVE, 1.7f));
        last.push_back(code("ENTER", OIS::KC_RETURN, 1.7f));
        rows.push_back(last);

        const float height = static_cast<float>(window_->getHeight());
        const float width = static_cast<float>(window_->getWidth());
        const float left = BarWidth(), right = width - BarWidth();
        const float gap = height * 0.01f;
        const float key_height = height * 0.095f;
        // The keyboard is at the bottom of the screen, with the same space under it as between the rows.
        const float top = height - gap - rows.size() * (key_height + gap);
        // Capital letters in the labels of the keys the shift changes.
        std::vector<Key> keys;
        for (size_t r = 0; r < rows.size(); ++ r){
            float total = 0;
            for (const Key& key : rows[r]) total += key.weight;
            const float unit = (right - left - gap * (rows[r].size() + 1)) / total;
            float x = left + gap;
            const float y = top + r * (key_height + gap) + key_height / 2.0f;
            for (Key key : rows[r]){
                const float w = key.weight * unit;
                key.centre = Ogre::Vector2(x + w / 2.0f, y);
                key.half = Ogre::Vector2(w / 2.0f, key_height / 2.0f);
                x += w + gap;
                if (key.kind == Key::CHARACTER && key.lower >= 'a' && key.lower <= 'z') key.upper = key.lower - 32;
                keys.push_back(key);
            }
        }
        return keys;
    }

    void AndroidTouchControls::DrawKeyboard(){
        const float height = static_cast<float>(window_->getHeight());
        const std::vector<KeyboardKey> keys = KeyboardKeys();
        for (size_t i = 0; i < keys.size(); ++ i){
            const KeyboardKey& key = keys[i];
            const bool pressed = std::any_of(
              pointer_keyboard_.begin(), pointer_keyboard_.end(),
              [i](const std::pair<const int, int>& entry){return entry.second == static_cast<int>(i);}
            ) || (key.kind == KeyboardKey::SHIFT && shift_);
            const Ogre::Vector2 a = key.centre - key.half, c = key.centre + key.half;
            Quad(a, Ogre::Vector2(c.x, a.y), c, Ogre::Vector2(a.x, c.y), Ogre::ColourValue(0.1f, 0.1f, 0.12f, pressed ? 0.9f : 0.78f));
            Ogre::ColourValue edge(0.82f, 0.82f, 0.82f, pressed ? 0.95f : 0.5f);
            const float line = std::max(2.0f, height * 0.003f);
            Quad(a, Ogre::Vector2(c.x, a.y), Ogre::Vector2(c.x, a.y + line), Ogre::Vector2(a.x, a.y + line), edge);
            Quad(Ogre::Vector2(a.x, c.y - line), Ogre::Vector2(c.x, c.y - line), c, Ogre::Vector2(a.x, c.y), edge);
            Quad(a, Ogre::Vector2(a.x + line, a.y), Ogre::Vector2(a.x + line, c.y), Ogre::Vector2(a.x, c.y), edge);
            Quad(Ogre::Vector2(c.x - line, a.y), Ogre::Vector2(c.x, a.y), c, Ogre::Vector2(c.x - line, c.y), edge);
            // The font only has capitals: the letters are always shown as them.
            char single[2] = {(key.lower >= 'a' && key.lower <= 'z') ? static_cast<char>(key.lower - 32) : (shift_ ? key.upper : key.lower), 0};
            const char* label = key.label != nullptr ? key.label : single;
            const size_t length = std::char_traits<char>::length(label);
            const float scale = std::max(1.0f, std::min(
              key.half.y * 2.0f * 0.36f / 7.0f, key.half.x * 2.0f * 0.8f / (length * 6.0f - 1.0f)
            ));
            Text(label, key.centre, scale, Ogre::ColourValue(1, 1, 1, pressed ? 1.0f : 0.9f));
        }
    }

    void AndroidTouchControls::DrawDebugPanel(){
        const float height = static_cast<float>(window_->getHeight());
        const Ogre::ColourValue row_colours[3] = {
          Ogre::ColourValue(0.55f, 0.8f, 1.0f), Ogre::ColourValue(1.0f, 0.9f, 0.4f), Ogre::ColourValue(1.0f, 0.6f, 0.3f)
        };
        for (const DebugCell& cell : DebugCells()){
            const Ogre::ColourValue& base = row_colours[cell.row];
            const bool pressed = std::any_of(
              pointer_debug_.begin(), pointer_debug_.end(),
              [&cell](const std::pair<const int, int>& entry){return entry.second == cell.row * DEBUG_COLUMNS + cell.column;}
            );
            Ogre::ColourValue fill(0.0f, 0.0f, 0.0f, pressed ? 0.7f : 0.4f);
            const Ogre::Vector2 a = cell.centre - cell.half, c = cell.centre + cell.half;
            Quad(a, Ogre::Vector2(c.x, a.y), c, Ogre::Vector2(a.x, c.y), fill);
            Ogre::ColourValue edge = base;
            edge.a = pressed ? 0.95f : 0.55f;
            const float line = std::max(2.0f, height * 0.003f);
            Quad(a, Ogre::Vector2(c.x, a.y), Ogre::Vector2(c.x, a.y + line), Ogre::Vector2(a.x, a.y + line), edge);
            Quad(Ogre::Vector2(a.x, c.y - line), Ogre::Vector2(c.x, c.y - line), c, Ogre::Vector2(a.x, c.y), edge);
            Quad(a, Ogre::Vector2(a.x + line, a.y), Ogre::Vector2(a.x + line, c.y), Ogre::Vector2(a.x, c.y), edge);
            Quad(Ogre::Vector2(c.x - line, a.y), Ogre::Vector2(c.x, a.y), c, Ogre::Vector2(c.x - line, c.y), edge);
            // All the texts have the size that fits the longest ones, of 4 letters, in the cell.
            const float scale = std::max(1.0f, std::floor(cell.half.x * 2.0f * 0.9f / 23.0f));
            Ogre::ColourValue text = base;
            text.a = pressed ? 1.0f : 0.75f;
            Text(cell.label, cell.centre, scale, text);
        }
    }

    void AndroidTouchControls::Draw(){
        vertices_.clear();
        const float height = static_cast<float>(window_->getHeight());
        // The stick: where the thumb is, or at rest.
        const bool active = stick_pointer_ >= 0;
        const Ogre::Vector2 base = active ? stick_origin_ : StickRest();
        const Ogre::Vector2 thumb = active ? stick_position_ : base;
        const float radius = STICK_RADIUS * height * Scale();
        const Ogre::ColourValue white(1, 1, 1, active ? 0.5f : IDLE_ALPHA * 0.8f);
        Ring(base, radius, std::max(2.0f, radius * 0.06f), white);
        Disc(thumb, radius * 0.42f, Ogre::ColourValue(1, 1, 1, active ? PRESSED_ALPHA : IDLE_ALPHA));
        for (const Control& control : controls_) DrawControl(control);
        if (debug_open_ && !KeyboardOpen()) DrawDebugPanel();
        if (KeyboardOpen()) DrawKeyboard();

        const size_t count = vertices_.size() / QuadWriter::VERTEX_SIZE;
        if (count == 0) return;
        float* destination = static_cast<float*>(buffer_->lock(Ogre::HardwareBuffer::HBL_DISCARD));
        std::copy(vertices_.begin(), vertices_.end(), destination);
        buffer_->unlock();
        operation_.vertexData->vertexCount = count;

        Ogre::RenderSystem* render_system = Ogre::Root::getSingleton().getRenderSystem();
        // Over the whole window, not the viewport of the game.
        render_system->_setViewport(window_->getViewport(0));
        render_system->setScissorTest(false);
        QuadShaders::Use(
          *Ogre::Root::getSingleton().getSceneManager("Scene"), *render_system, material_->getTechnique(0)->getPass(0)
        );
        render_system->_render(operation_);
    }

    void AndroidTouchControls::postViewportUpdate(const Ogre::RenderTargetViewportEvent& event){
        // After the last viewport, the one of the game.
        if (!visible_ || window_->getNumViewports() == 0) return;
        if (event.source != window_->getViewport(window_->getNumViewports() - 1)) return;
        Draw();
    }
}

#endif
