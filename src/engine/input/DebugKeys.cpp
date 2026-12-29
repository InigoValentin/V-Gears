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

#include "engine/input/DebugKeys.h"

#include <algorithm>
#include <functional>
#include <string>
#include <vector>
#include <OIS/OIS.h>
#include <OgreStringConverter.h>
#include "engine/config/ConfigCmdHandler.h"
#include "engine/config/ConfigVar.h"
#include "engine/config/ConfigVarHandler.h"
#include "engine/entity/EntityManager.h"
#include "engine/graphics/DebugDraw.h"
#include "engine/script/ScriptManager.h"
#include "engine/ui/Console.h"

namespace{

    /// One debug key.
    struct DebugKey{
        int key;
        bool shift;
        bool control;
        /// Name shown in the help overlay.
        std::string name;
        /// What it does, shown in the help overlay.
        std::string description;
        std::function<void()> action;
    };

    /// Seconds the notice of the last action stays on the screen.
    const float NOTICE_SECONDS = 2.5f;

    bool help_visible = false;
    std::string notice;
    float notice_time = 0;

    void Notify(const std::string& text){
        notice = text;
        notice_time = NOTICE_SECONDS;
    }

    ConfigVar* Var(const char* name){return ConfigVarHandler::getSingleton().Find(name);}

    /**
     * Runs a command of the configuration (the same ones the console runs).
     */
    void RunCommand(const char* name, const std::string& argument = ""){
        ConfigCmd* cmd = ConfigCmdHandler::getSingleton().Find(name);
        if (cmd == nullptr) return;
        Ogre::StringVector params;
        params.push_back(name);
        if (argument != "") params.push_back(argument);
        cmd->GetHandler()(params);
    }

    /**
     * Runs a debug function of the scripts, and shows the notice it returns. The functions check by
     * themselves that they apply.
     *
     * @param[in] call Lua call, like "DebugTools.add_gil()".
     */
    void RunScript(const std::string& call){
        const std::string text = ScriptManager::getSingleton().EvaluateString(call);
        if (text != "") Notify(text);
    }

    /**
     * Runs a debug function of the battle. Outside battles it does nothing.
     */
    void RunBattle(const char* function){
        if (!EntityManager::getSingleton().IsBattleModule()) return;
        RunScript(std::string("UiContainer.BattleUi:") + function + "()");
    }

    void ToggleConsole(){
        if (Console::getSingleton().IsVisible()) Console::getSingleton().SetToHide();
        else Console::getSingleton().SetToVisible();
    }

    void ToggleHelp(){
        help_visible = !help_visible;
    }

    /**
     * Moves the game speed to the next value of the list of speeds, or to the previous one. If the current speed is not
     * in the list (it was set from the console, for example) it goes to the closest value in that direction, so a press
     * always changes it, unless it is already at the end of the list.
     *
     * @param[in] up True to go to a faster speed, false to a slower one.
     */
    void ChangeSpeed(const bool up){
        static const float SPEEDS[] = {0.0f, 0.5f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f};
        static const int COUNT = sizeof(SPEEDS) / sizeof(SPEEDS[0]);
        static const float EPSILON = 0.001f;
        ConfigVar* speed = Var("timer_scale_game");
        if (speed == nullptr) return;
        const float current = speed->GetF();
        float value = current;
        if (up){
            value = SPEEDS[COUNT - 1];
            for (int i = 0; i < COUNT; ++ i) if (SPEEDS[i] > current + EPSILON){value = SPEEDS[i]; break;}
        }
        else{
            value = SPEEDS[0];
            for (int i = COUNT - 1; i >= 0; -- i) if (SPEEDS[i] < current - EPSILON){value = SPEEDS[i]; break;}
        }
        // Values past the ends of the list are brought back into it.
        value = std::max(SPEEDS[0], std::min(SPEEDS[COUNT - 1], value));
        speed->SetF(value);
        Notify("Game speed: x" + Ogre::StringConverter::toString(value, 1));
    }

    void TogglePause(){
        ConfigVar* speed = Var("timer_scale_game");
        if (speed == nullptr) return;
        const bool paused = speed->GetF() == 0.0f;
        speed->SetF(paused ? 1.0f : 0.0f);
        Notify(paused ? "Game speed: x1.0" : "Game paused");
    }

    /**
     * Enables or disables the random encounters, in the fields and in the world map.
     */
    void ToggleEncounters(){
        ConfigVar* multiplier = Var("encounter_multiplier");
        if (multiplier == nullptr) return;
        const bool enabled = multiplier->GetF() > 0.0f;
        multiplier->SetF(enabled ? 0.0f : 1.0f);
        Notify(enabled ? "Random encounters: OFF" : "Random encounters: ON");
    }

    void TakeScreenshot(){
        RunCommand("screenshot");
        Notify("Screenshot saved");
    }

    void ShowBeginMenu(const bool show){
        RunCommand(
          "script_run_string",
          std::string("script:request( Script.UI, \"BeginMenu\", \"") + (show ? "show" : "hide")
          + "\", 0 )"
        );
    }

    /**
     * Sets the next value of a list of values of a variable (after the last one, the first one
     * again). A variable with a value not in the list gets the first one.
     *
     * @param[in] label Name shown in the notice.
     * @param[in] variable Name of the variable.
     * @param[in] values The values, in order.
     * @param[in] mirror Optional name of another variable that gets the same value. It is used
     * when one overlay is drawn by two modules, each one with its own variable.
     */
    void Cycle(
      const char* label, const char* variable, const std::vector<std::string>& values,
      const char* mirror = nullptr
    ){
        ConfigVar* var = Var(variable);
        if (var == nullptr || values.empty()) return;
        size_t next = 0;
        const std::string current = var->GetS();
        for (size_t i = 0; i < values.size(); ++ i){
            if (values[i] == current){
                next = (i + 1) % values.size();
                break;
            }
        }
        var->SetS(values[next]);
        if (mirror != nullptr){
            ConfigVar* other = Var(mirror);
            if (other != nullptr) other->SetS(values[next]);
        }
        Notify(std::string(label) + ": " + values[next]);
    }

    bool IsFunctionKey(const int button){
        return (button >= OIS::KC_F1 && button <= OIS::KC_F10)
          || button == OIS::KC_F11 || button == OIS::KC_F12
          || button == OIS::KC_F13 || button == OIS::KC_F14 || button == OIS::KC_F15;
    }

    /**
     * Switches an on / off variable. Any value that means true ("1", "true"...) is on.
     */
    void Toggle(const char* label, const char* variable, const char* mirror = nullptr){
        ConfigVar* var = Var(variable);
        if (var == nullptr) return;
        const std::string next = var->GetB() ? "0" : "1";
        var->SetS(next);
        if (mirror != nullptr){
            ConfigVar* other = Var(mirror);
            if (other != nullptr) other->SetS(next);
        }
        Notify(std::string(label) + ": " + next);
    }

    /**
     * Ctrl+Shift+F1: ends the battle, locks or unlocks Save in a field, or lets the player go over
     * any terrain in the world map.
     */
    void ContextKey1(){
        const EntityManager& entities = EntityManager::getSingleton();
        if (entities.IsBattleModule()) RunBattle("debug_end_battle");
        else if (entities.IsWorldModule()) Toggle("All terrains", "debug_all_terrain");
        else RunScript("DebugTools.toggle_save()");
    }

    /**
     * Ctrl+Shift+F2: wins the battle, or locks or unlocks PHS in a field.
     */
    void ContextKey2(){
        const EntityManager& entities = EntityManager::getSingleton();
        if (entities.IsBattleModule()) RunBattle("debug_win_battle");
        else if (!entities.IsWorldModule()) RunScript("DebugTools.toggle_phs()");
    }

    /**
     * The debug keys. Built when first used.
     */
    const std::vector<DebugKey>& GetKeys(){
        static const std::vector<DebugKey> keys = {
          {OIS::KC_F1, false, false, "F1", "Open / close the console", ToggleConsole},
          {OIS::KC_F2, false, false, "F2", "Show / hide this help", ToggleHelp},
          {OIS::KC_F3, false, false, "F3", "Increase the game speed (0, 0.5, 1, 2, 3, 4, 5, 6)", []{ChangeSpeed(true);}},
          {OIS::KC_F4, false, false, "F4", "Decrease the game speed (0, 0.5, 1, 2, 3, 4, 5, 6)", []{ChangeSpeed(false);}},
          {OIS::KC_F5, false, false, "F5", "Pause / normal game speed", TogglePause},
          {OIS::KC_F6, false, false, "F6", "Random encounters on / off", ToggleEncounters},
          {OIS::KC_F7, false, false, "F7", "Screenshot", TakeScreenshot},
          {OIS::KC_F8, false, false, "F8", "Open the begin menu", []{ShowBeginMenu(true);}},
          {OIS::KC_F9, false, false, "F9", "Close the begin menu", []{ShowBeginMenu(false);}},

          {OIS::KC_F1, true, false, "Shift+F1", "FPS", []{Toggle("FPS", "debug_fps");}},
          {
            OIS::KC_F2, true, false, "Shift+F2", "Script debug (system, entity, ui, all, off)",
            []{Cycle("Script debug", "debug_script", {"1", "2", "3", "4", "0"});}
          },
          {
            OIS::KC_F3, true, false, "Shift+F3", "UI debug (1, 2, off)",
            []{Cycle("UI debug", "debug_ui", {"1", "2", "0"});}
          },
          {
            OIS::KC_F4, true, false, "Shift+F4", "Background: scroll, layers, areas, palettes",
            []{Toggle("Background debug", "debug_background2d");}
          },
          {
            OIS::KC_F5, true, false, "Shift+F5", "Grid and axes with rulers",
            []{Toggle("Grid and axes", "debug_axis");}
          },
          {
            OIS::KC_F6, true, false, "Shift+F6", "Walkmesh (1, 2 with triangle numbers, off)",
            []{Cycle("Walkmesh", "debug_walkmesh", {"1", "2", "0"});}
          },
          {
            OIS::KC_F7, true, false, "Shift+F7", "Triggers and points (1, 2 with details, off)",
            []{Cycle("Triggers", "debug_trigger", {"1", "2", "0"});}
          },
          {
            OIS::KC_F8, true, false, "Shift+F8", "Message",
            []{Toggle("Message debug", "debug_message");}
          },
          {
            OIS::KC_F9, true, false, "Shift+F9", "Entities (1, 2 with details and list, off)",
            []{Cycle("Entity debug", "debug_entity", {"1", "2", "0"});}
          },

          {
            OIS::KC_F1, true, true, "Ctrl+Shift+F1", "Battle: end it. Field: Save. World: all terrains",
            ContextKey1
          },
          {
            OIS::KC_F2, true, true, "Ctrl+Shift+F2", "Battle: win it. Field: PHS",
            ContextKey2
          },
          {
            OIS::KC_F3, true, true, "Ctrl+Shift+F3", "Battle: restore the party",
            []{RunBattle("debug_restore_party");}
          },
          {
            OIS::KC_F4, true, true, "Ctrl+Shift+F4", "Battle: invulnerable party on / off",
            []{RunBattle("debug_toggle_invulnerable");}
          },
          {
            OIS::KC_F5, true, true, "Ctrl+Shift+F5", "Battle: 9999 mode on / off",
            []{RunBattle("debug_toggle_max_damage");}
          },
          {
            OIS::KC_F6, true, true, "Ctrl+Shift+F6", "Battle: next formation camera",
            []{RunBattle("debug_next_camera");}
          },
          {
            OIS::KC_F7, true, true, "Ctrl+Shift+F7", "Battle: fill the limit of who is choosing",
            []{RunBattle("debug_fill_limit");}
          },
          {
            OIS::KC_F8, true, true, "Ctrl+Shift+F8", "Party: one level up",
            []{RunScript("DebugTools.level_up_party()");}
          },
          {
            OIS::KC_F9, true, true, "Ctrl+Shift+F9", "Add 1000 gil",
            []{RunScript("DebugTools.add_gil()");}
          },
        };
        return keys;
    }

}

namespace DebugKeys{

    bool IsReserved(const int button){
        return IsFunctionKey(button)
          || button == OIS::KC_LSHIFT || button == OIS::KC_RSHIFT
          || button == OIS::KC_LCONTROL || button == OIS::KC_RCONTROL;
    }

    bool Handle(
      const int button, const bool shift, const bool control, const bool alt,
      const bool console_visible
    ){
        // Alt combinations are not debug keys. Alt+F4 quits, for example.
        if (alt) return false;
        for (const DebugKey& debug_key : GetKeys()){
            if (debug_key.key != button || debug_key.shift != shift || debug_key.control != control)
                continue;
            // With the console open the keys must not do anything else than closing it.
            if (console_visible && debug_key.key != OIS::KC_F1) return true;
            debug_key.action();
            return true;
        }
        // The other function keys do nothing, but they are never used for anything else.
        return IsFunctionKey(button);
    }

    /**
     * The lines of the help overlay, one per debug key. On a keyboard each one has the combination of keys. On Android
     * there are no such keys, and each line is the name of the button of the panel of debug keys that does it; the keys
     * that do different things in the field, the battle and the world map have a line for each, even if they don't
     * apply to the module that is running.
     */
    std::vector<std::string> HelpLines(){
        std::vector<std::string> lines;
#ifdef __ANDROID__
        static const char* const PLAIN[] = {"CONS", "HELP", "SPD+", "SPD-", "PAUS", "ENC", "SHOT", "MENU", "HIDE"};
        static const char* const SHIFT[] = {"FPS", "SCRP", "UI", "BG", "GRID", "WALK", "TRIG", "MSG", "ENT"};
        // With Ctrl and Shift: one button per function (F1 and F2 do one thing in each module).
        static const char* const CONTROL[][2] = {
          {"END", "Battle: end it"}, {"SAVE", "Field: lock / unlock Save"}, {"TERR", "World: all terrains on / off"},
          {"WIN", "Battle: win it"}, {"PHS", "Field: lock / unlock PHS"},
          {"HEAL", "Battle: restore the party"}, {"INVL", "Battle: invulnerable party on / off"},
          {"9999", "Battle: 9999 mode on / off"}, {"CAM", "Battle: next formation camera"},
          {"LMT", "Battle: fill the limit of who is choosing"}, {"LVUP", "Party: one level up"},
          {"GIL", "Add 1000 gil"}
        };
        // The first entry of the table of buttons of each F key with Ctrl and Shift, and how many it has.
        static const int FIRST[] = {0, 3, 5, 6, 7, 8, 9, 10, 11};
        static const int COUNT[] = {3, 2, 1, 1, 1, 1, 1, 1, 1};
        for (const DebugKey& debug_key : GetKeys()){
            const int index = debug_key.key - OIS::KC_F1;
            if (index < 0 || index >= 9){
                lines.push_back(debug_key.name + ": " + debug_key.description);
                continue;
            }
            if (!debug_key.control){
                lines.push_back(std::string(debug_key.shift ? SHIFT[index] : PLAIN[index]) + ": " + debug_key.description);
                continue;
            }
            for (int i = 0; i < COUNT[index]; ++ i)
                lines.push_back(std::string(CONTROL[FIRST[index] + i][0]) + ": " + CONTROL[FIRST[index] + i][1]);
        }
#else
        for (const DebugKey& debug_key : GetKeys()) lines.push_back(debug_key.name + ": " + debug_key.description);
#endif
        return lines;
    }

    void Draw(const float delta_time){
        if (notice_time > 0) notice_time -= delta_time;
        if (!help_visible && notice_time <= 0) return;
        DEBUG_DRAW.SetScreenSpace(true);
        // The notice of the last action is in the middle at the top.
        if (notice_time > 0){
            DEBUG_DRAW.SetTextAlignment(DEBUG_DRAW.CENTER);
            DEBUG_DRAW.SetColour(Ogre::ColourValue(1, 1, 0, 1));
            DEBUG_DRAW.Text(DEBUG_DRAW.ScreenWidth() / 2, 10, notice);
        }
        // The help is a list in the middle, under the notice.
        if (help_visible){
            const float top = 34;
            const float line_height = 16;
            const std::vector<std::string> lines = HelpLines();
            float width = 0;
            for (const std::string& line : lines) width = std::max(width, DEBUG_DRAW.TextWidth(line));
            DEBUG_DRAW.SetColour(Ogre::ColourValue(0, 0, 0, 0.6f));
            const float left = (DEBUG_DRAW.ScreenWidth() - width) / 2;
            DEBUG_DRAW.Quad(
              left - 4, top - 4, left + width + 4, top - 4,
              left + width + 4, top + lines.size() * line_height, left - 4,
              top + lines.size() * line_height
            );
            DEBUG_DRAW.SetTextAlignment(DEBUG_DRAW.LEFT);
            DEBUG_DRAW.SetColour(Ogre::ColourValue(1, 1, 1, 1));
            float y = top;
            for (const std::string& line : lines){
                DEBUG_DRAW.Text(left, y, line);
                y += line_height;
            }
        }
    }

}
