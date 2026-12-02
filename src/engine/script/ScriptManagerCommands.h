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

#include "engine/config/ConfigCmdHandler.h"
#include "engine/ui/Console.h"

/**
 * Runs a script string.
 *
 * @param[in] params Script parameters. Exactly three are required. The first
 * one is the command name and it's not evaluated here. The second one must be
 * the line to execute. If less than three parameter are passed, a usage string
 * will be printed instead, and nothing will be done.
 */
void CmdScriptRunString(const Ogre::StringVector& params){
    if(params.size() < 2){
        Console::getSingleton().AddTextToOutput(
          "Usage: /script_run_string <string>"
        );
        return;
    }
    ScriptManager::getSingleton().RunString(params[1]);
}

/**
 * Runs a script string.
 *
 * @param[in] params Script parameters. Exactly three are required. The first
 * one is the command name and it's not evaluated here. The second one must be
 * the path to the file to execute. If less than three parameter are passed, a
 * usage string will be printed instead, and nothing will be done.
 */
void CmdScriptRunFile(const Ogre::StringVector& params){
    if(params.size() < 2){
        Console::getSingleton().AddTextToOutput(
          "Usage: /script_run_file <file name>"
        );
        return;
    }
    ScriptManager::getSingleton().RunFile(params[1]);
}

/**
 * Unlocks Save in the main menu (for debugging).
 *
 * @param[in] params Command parameters. Not used.
 */
void CmdEnableSave(const Ogre::StringVector& params){
    ScriptManager::getSingleton().RunString("return MenuAccess.set_enabled('SAVE', true)");
}

/**
 * Locks Save in the main menu (for debugging).
 *
 * @param[in] params Command parameters. Not used.
 */
void CmdDisableSave(const Ogre::StringVector& params){
    ScriptManager::getSingleton().RunString("return MenuAccess.set_enabled('SAVE', false)");
}

/**
 * Unlocks PHS in the main menu (for debugging).
 *
 * @param[in] params Command parameters. Not used.
 */
void CmdEnablePhs(const Ogre::StringVector& params){
    ScriptManager::getSingleton().RunString("return MenuAccess.set_enabled('PHS', true)");
}

/**
 * Locks PHS in the main menu (for debugging).
 *
 * @param[in] params Command parameters. Not used.
 */
void CmdDisablePhs(const Ogre::StringVector& params){
    ScriptManager::getSingleton().RunString("return MenuAccess.set_enabled('PHS', false)");
}

void ScriptManager::InitCmd(){
    ConfigCmdHandler::getSingleton().AddCommand(
      "script_run_string", "Run script string", "", CmdScriptRunString, NULL
    );
    ConfigCmdHandler::getSingleton().AddCommand(
      "script_run_file", "Run script file", "", CmdScriptRunFile, NULL
    );
    ConfigCmdHandler::getSingleton().AddCommand(
      "enable_save", "Unlock Save in the main menu", "", CmdEnableSave, NULL
    );
    ConfigCmdHandler::getSingleton().AddCommand(
      "disable_save", "Lock Save in the main menu", "", CmdDisableSave, NULL
    );
    ConfigCmdHandler::getSingleton().AddCommand(
      "enable_phs", "Unlock PHS in the main menu", "", CmdEnablePhs, NULL
    );
    ConfigCmdHandler::getSingleton().AddCommand(
      "disable_phs", "Lock PHS in the main menu", "", CmdDisablePhs, NULL
    );
}
