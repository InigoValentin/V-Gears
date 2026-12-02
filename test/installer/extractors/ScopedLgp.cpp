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

#include <boost/filesystem.hpp>
#include <boost/test/unit_test.hpp>
#include "EngineHost.h"
#include "installer/extractors/ScopedLgp.h"

BOOST_AUTO_TEST_CASE(TestScopedLgpAddsTheLocationWhileItLives){
    EngineHost::Host& host = EngineHost::Get();
    const boost::filesystem::path folder = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path();
    boost::filesystem::create_directories(folder);
    Ogre::ResourceGroupManager& groups = Ogre::ResourceGroupManager::getSingleton();
    {
        ScopedLgp scoped(Ogre::Root::getSingletonPtr(), folder.string(), "FileSystem", "ScopedLgpTestGroup");
        BOOST_CHECK(groups.resourceLocationExists(folder.string(), "ScopedLgpTestGroup"));
    }
    BOOST_CHECK(!groups.resourceLocationExists(folder.string(), "ScopedLgpTestGroup"));
    // Without Ogre it does nothing, neither when it is made nor when it goes away.
    {
        ScopedLgp nothing(nullptr, folder.string(), "FileSystem", "ScopedLgpTestGroup");
        BOOST_CHECK(!groups.resourceLocationExists(folder.string(), "ScopedLgpTestGroup"));
    }
    boost::filesystem::remove_all(folder);
    (void) host;
}
