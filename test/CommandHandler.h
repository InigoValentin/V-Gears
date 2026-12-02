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

#include <memory>
#include "TestLog.h"
#include "engine/config/ConfigCmdHandler.h"

namespace CommandHandler{

    /**
     * The handler of the commands of the console, which is a singleton that other classes of the engine use when they
     * start. It is made once and lives until the end of the program.
     */
    inline ConfigCmdHandler& Get(){
        static std::unique_ptr<ConfigCmdHandler> handler;
        if (handler == nullptr){
            TestLog::Ensure();
            handler.reset(new ConfigCmdHandler());
        }
        return *handler;
    }

}
