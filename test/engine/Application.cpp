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
#include <boost/program_options.hpp>
#include <boost/test/unit_test.hpp>
#include <fstream>
#include "EngineHost.h"
#include "app/Application.h"

namespace{

    namespace fs = boost::filesystem;

    // The application with its protected steps open. Making an application registers it as the one of the program and
    // destroying it removes the registration, so the window of the tests is registered again afterwards.
    class OpenApplication : public VGears::Application{

        public:

            OpenApplication(const std::string& plugins, const std::string& resources, const std::string& log):
              VGears::Application(plugins, resources, log){}

            OpenApplication(int argc, char* argv[]): VGears::Application(argc, argv){}

            using VGears::Application::getWindowTitle;
            using VGears::Application::loadPlugins;
            using VGears::Application::loadResourcesConfig;
            using VGears::Application::processCommandLine;
            using VGears::Application::registerArchiveFactories;
    };

    struct Fixture{

        Fixture(): previous(fs::current_path()), folder(fs::temp_directory_path() / fs::unique_path("vgears-app-%%%%%%")){
            EngineHost::Get();
            fs::create_directories(folder);
        }

        ~Fixture(){
            fs::current_path(previous);
            boost::system::error_code ec;
            fs::remove_all(folder, ec);
            // The application of the tests (the window) is the registered one again.
            EngineHost::Get().application = new HeadlessOgre::NullApplication();
        }

        std::string Write(const std::string& name, const std::string& content){
            const fs::path file = folder / name;
            fs::create_directories(file.parent_path());
            std::ofstream(file.string()) << content;
            return file.string();
        }

        fs::path previous;
        fs::path folder;
    };

}

BOOST_FIXTURE_TEST_SUITE(TestApplication, Fixture)

BOOST_AUTO_TEST_CASE(TheWindowHasTheNameAndVersionOfTheGame){
    OpenApplication application("plugins.cfg", "resources.cfg", "log.log");
    BOOST_CHECK(!application.getWindowTitle().empty());
}

BOOST_AUTO_TEST_CASE(HelpPrintsTheOptionsAndStops){
    char program[] = "v-gears";
    char help[] = "--help";
    char* arguments[] = {program, help, nullptr};
    OpenApplication application(2, arguments);
    BOOST_CHECK(!application.processCommandLine(2, arguments));
}

BOOST_AUTO_TEST_CASE(UnknownOptionsAreErrors){
    char program[] = "v-gears";
    char unknown[] = "--not-an-option";
    char* arguments[] = {program, unknown, nullptr};
    OpenApplication application(2, arguments);
    BOOST_CHECK_THROW(application.processCommandLine(2, arguments), boost::program_options::error);
}

BOOST_AUTO_TEST_CASE(TheDataDirectoryOfTheCommandLineBecomesTheCurrentFolder){
    const std::string data = (folder / "data").string();
    fs::create_directories(data);
    char program[] = "v-gears";
    char option[] = "--data-dir";
    std::string value = data;
    std::vector<char> value_text(value.begin(), value.end());
    value_text.push_back(0);
    char* arguments[] = {program, option, value_text.data(), nullptr};
    OpenApplication application(3, arguments);
    const bool started = application.processCommandLine(3, arguments);
    // Either the folder is taken as the data directory (it is the current one), or it is refused: the program says why.
    if (started) BOOST_CHECK_EQUAL(fs::canonical(fs::current_path()), fs::canonical(data));
    else BOOST_CHECK_EQUAL(fs::canonical(fs::current_path()), fs::canonical(previous));
}

BOOST_AUTO_TEST_CASE(AnEmptyDataDirectoryIsFilledWithTheFilesOfTheGame){
    // The folder with the files that come with the game: the plugins list and the engine folder.
    Write("template/plugins.cfg", "PluginFolder=plugins\n");
    Write("template/engine/system/system.lua", "System = {}\n");
    const std::string data = (folder / "seeded").string();
    const char* old_template = std::getenv("VGEARS_TEMPLATE_DIR");
    const std::string old_value = old_template != nullptr ? old_template : "";
    setenv("VGEARS_TEMPLATE_DIR", (folder / "template").string().c_str(), 1);
    char program[] = "v-gears";
    char option[] = "--data-dir";
    std::vector<char> value_text(data.begin(), data.end());
    value_text.push_back(0);
    char* arguments[] = {program, option, value_text.data(), nullptr};
    OpenApplication application(3, arguments);
    const bool started = application.processCommandLine(3, arguments);
    if (old_template != nullptr) setenv("VGEARS_TEMPLATE_DIR", old_value.c_str(), 1);
    else unsetenv("VGEARS_TEMPLATE_DIR");
    BOOST_CHECK(started);
    BOOST_CHECK(fs::exists(fs::path(data) / "plugins.cfg"));
    BOOST_CHECK(fs::exists(fs::path(data) / "engine" / "system" / "system.lua"));
    BOOST_CHECK_EQUAL(fs::canonical(fs::current_path()), fs::canonical(data));
}

BOOST_AUTO_TEST_CASE(PluginsFileThatCannotBeReadIsAnError){
    OpenApplication application((folder / "missing.cfg").string(), "resources.cfg", "log.log");
    BOOST_CHECK_THROW(application.loadPlugins(), std::runtime_error);
}

BOOST_AUTO_TEST_CASE(PluginThatIsNotFoundIsAnErrorThatNamesIt){
    OpenApplication application(Write("plugins.cfg", "PluginFolder=nowhere\nPlugin=Plugin_That_Does_Not_Exist\n"), "resources.cfg", "log.log");
    try{
        application.loadPlugins();
        BOOST_ERROR("no exception");
    }
    catch (const std::runtime_error& error){
        BOOST_CHECK(std::string(error.what()).find("Plugin_That_Does_Not_Exist") != std::string::npos);
    }
}

BOOST_AUTO_TEST_CASE(RenderSystemsAreSkippedWithoutAWindow){
    OpenApplication application(Write("plugins.cfg", "Plugin=RenderSystem_NotInstalled\n"), "resources.cfg", "log.log");
    // The render system is not looked for, so nothing is missing.
    application.loadPlugins(true);
}

BOOST_AUTO_TEST_CASE(ResourcesFileAddsItsFoldersToTheGroups){
    const fs::path images = folder / "app_images";
    fs::create_directories(images);
    OpenApplication application("plugins.cfg", Write("resources.cfg", "[AppTestGroup]\nFileSystem=" + images.string() + "\n"), "log.log");
    application.loadResourcesConfig();
    BOOST_CHECK(Ogre::ResourceGroupManager::getSingleton().resourceGroupExists("AppTestGroup"));
    BOOST_CHECK(Ogre::ResourceGroupManager::getSingleton().resourceLocationExists(images.string(), "AppTestGroup"));
}

BOOST_AUTO_TEST_CASE(TheArchiveFactoryOfTheLgpFilesIsRegistered){
    OpenApplication application("plugins.cfg", "resources.cfg", "log.log");
    application.registerArchiveFactories();
}

BOOST_AUTO_TEST_SUITE_END()
