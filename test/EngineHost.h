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

#include <boost/filesystem.hpp>
#include <fstream>
#include <vector>
#include "CommandHandler.h"
#include "HeadlessOgre.h"
#include "TestLog.h"
#include "engine/Timer.h"
#include "engine/entity/EntityManager.h"
#include "engine/script/LuaIncludes.h"
#include "engine/script/ScriptManager.h"
#include "engine/input/InputManager.h"
#include "engine/ui/Console.h"
#include "engine/ui/DialogsManager.h"
#include "engine/ui/TextHandler.h"
#include "engine/ui/UiFont.h"
#include "engine/ui/UiManager.h"
#include "engine/graphics/DebugDraw.h"
#include "engine/graphics/CameraManager.h"

/**
 * The singletons of the engine that the game objects use when they run, made once for all the tests, without a window
 * and without anything being drawn: Ogre with a render system that does nothing, the timer, the script manager (with
 * the Lua of the tests), the dialogs and the entity manager.
 *
 * They are never destroyed: they depend on each other when they are, and the program is ending anyway.
 */
namespace EngineHost{

    /** What the Lua scripts of the tests said, with record(value). */
    inline std::vector<std::string>& Recorded(){
        static std::vector<std::string> recorded;
        return recorded;
    }

    inline void BindRecord(lua_State* state){
        sol::state_view lua(state);
        lua.set_function("record", [](sol::object value){
            if (value.is<std::string>()) Recorded().push_back(value.as<std::string>());
            else if (value.is<double>()) Recorded().push_back(std::to_string(static_cast<long>(value.as<double>())));
            else Recorded().push_back("?");
        });
    }

    struct Host{
        HeadlessOgre::Context* ogre = nullptr;
        Timer* timer = nullptr;
        ScriptManager* scripts = nullptr;
        DialogsManager* dialogs = nullptr;
        DebugDraw* debug = nullptr;
        TextHandler* texts = nullptr;
        Console* console = nullptr;
        InputManager* input = nullptr;
        UiManager* ui = nullptr;
        HeadlessOgre::NullApplication* application = nullptr;
        CameraManager* camera = nullptr;
        EntityManager* entities = nullptr;
    };

    /** The engine, started the first time that it is asked for. */
    inline Host& Get(){
        static Host* host = nullptr;
        if (host == nullptr){
            host = new Host();
            TestLog::Ensure();
            CommandHandler::Get();
            host->ogre = &HeadlessOgre::Get();
            host->timer = new Timer();
            host->application = new HeadlessOgre::NullApplication();
            host->ogre->render_system->_setRenderTarget(&host->application->window);
            host->camera = new CameraManager();
            // The near distance that the engine sets makes a debug build of Ogre fail an assertion when it
            // builds the projection matrix.
            host->camera->GetCurrentCamera()->setNearClipDistance(0.1f);
            host->debug = new DebugDraw();
            // The script manager gives the entity manager and the camera manager to the scripts, so they go first.
            host->entities = new EntityManager();
            // The console keeps its history in the "user" folder of the folder where it runs: a folder with nothing.
            const boost::filesystem::path console_dir = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path();
            boost::filesystem::create_directories(console_dir / "user");
            const boost::filesystem::path before_console = boost::filesystem::current_path();
            boost::filesystem::current_path(console_dir);
            host->console = new Console();
            boost::filesystem::current_path(before_console);
            host->input = new InputManager();
            host->dialogs = new DialogsManager();
            host->texts = new TextHandler();
            host->ui = new UiManager();
            // A font for the widgets with text: 8x16 pixels for the letters, digits, space and a few signs.
            UiFont* font = new UiFont("test", "");
            font->SetImage("system/blank.png", 256, 256);
            font->SetHeight(16);
            for (const char* c = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 .,:;!?'-_%"; *c != 0; ++ c){
                UiCharData data = {};
                data.char_code = *c;
                data.x = (*c % 16) * 16;
                data.y = (*c / 16) * 16;
                data.width = 8;
                data.height = 16;
                font->AddCharData(data);
            }
            host->ui->AddFont(font);
            // The script manager reads its first files from the folder it runs in, and it is left there.
            const boost::filesystem::path dir = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path();
            boost::filesystem::create_directories(dir / "engine" / "system");
            boost::filesystem::create_directories(dir / "engine" / "scripts");
            std::ofstream((dir / "engine" / "system" / "system.lua").string().c_str())
              << "System = {}\nEntityContainer = {}\nUiContainer = {}\nTimer = {update = function() end}\n";
            std::ofstream((dir / "engine" / "scripts" / "_scripts.xml").string().c_str()) << "<scripts/>";
            const boost::filesystem::path previous = boost::filesystem::current_path();
            boost::filesystem::current_path(dir);
            host->scripts = new ScriptManager({BindRecord});
            boost::filesystem::current_path(previous);
            boost::filesystem::remove_all(dir);
        }
        return *host;
    }

}
