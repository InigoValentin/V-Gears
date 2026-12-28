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

#include <fstream>
#include <OgreRoot.h>
#include <OgreConfigFile.h>
#include <OgreArchiveManager.h>
#include <Overlay/OgreOverlaySystem.h>
#include <Overlay/OgreOverlayManager.h>
#include <Overlay/OgreFontManager.h>
#include <OIS/OIS.h>
#include "engine/GameState.h"
#include "app/Application.h"
#include "engine/audio/AudioManager.h"
#include "modules/battle/BattleBinds.h"
#include "modules/battle/BattleManager.h"
#include "engine/graphics/CameraManager.h"
#include "engine/config/ConfigCmdHandler.h"
#include "engine/config/ConfigFile.h"
#include "engine/config/ConfigVarHandler.h"
#include "engine/ui/Console.h"
#include "engine/graphics/DebugDraw.h"
#include "engine/entity/EntityManager.h"
#include "app/GameFrameListener.h"
#include "engine/input/InputManager.h"
#include "common/Logger.h"
#include "engine/save/SavemapHandler.h"
#include "engine/script/ScriptManager.h"
#include "engine/Timer.h"
#include "engine/ui/UiManager.h"
#include "engine/particles/ParticleSystemManager.h"
#include "engine/ui/DialogsManager.h"
#include "engine/ui/TextHandler.h"
#include "formats/field/LZSFLevelFileManager.h"
#include "formats/lgp/LGPArchiveFactory.h"
#include "formats/worldmap/WorldmapFileManager.h"
#include "modules/worldmap/WorldmapBinds.h"
#include "modules/worldmap/WorldmapModule.h"
#include "modules/minigame/HighwayModule.h"
#include "modules/minigame/ChocoboModule.h"
#include "modules/minigame/SnowboardModule.h"
#include "modules/minigame/SubmarineModule.h"
#include "modules/minigame/MinigameBinds.h"
#ifdef __ANDROID__
#include "app/AndroidApp.h"
#endif

/**
 * Main application function
 *
 * @param[in] argc Number of command line arguments.
 * @param[in] argv List of command line arguments.
 * @return 0 on sucess, an error code on error.
 */
#ifdef __ANDROID__
// The activity (AndroidApp.cpp) calls this, in a thread of its own.
int VGearsMain(int argc, char *argv[]){
#else
int main(int argc, char *argv[]){
#endif
    try{
        VGears::Application app(argc, argv);
        // Re-finalize singleton registration after object construction is complete
        // to avoid UBSAN vptr initialization warnings during base class constructor
        VGears::Application::FinalizeSingletonRegistration(&app);
        if (!app.initOgre()) return 0;
        Ogre::Root *root(app.getRoot());
        Ogre::RenderWindow *window(app.getRenderWindow());
        Ogre::SceneManager *scene_manager(nullptr);

        auto timer = std::make_unique<Timer>();
        auto particle_system_manager = std::make_unique<ParticleSystemManager>();

        // Set scene camera and viewport for other modules.
        // Create this before initialize particle because some of them use
        // scene to create themselves.
        scene_manager = root->createSceneManager(Ogre::ST_GENERIC, "Scene");
        // TODO: Why is this used twice?
#ifdef __ANDROID__
        // OpenGL ES has no fixed pipeline: the shaders of the models are made from their materials.
        VGears::AndroidApp::InitialiseShaderGenerator(scene_manager);
#endif
        scene_manager->setAmbientLight(Ogre::ColourValue(1, 1, 1));
        scene_manager->setAmbientLight(Ogre::ColourValue(0.5, 0.5, 0.5));
        Ogre::Light *directionalLight(scene_manager->createLight("directionalLight"));
        directionalLight->setType(Ogre::Light::LT_DIRECTIONAL);
        directionalLight->setDiffuseColour(Ogre::ColourValue(0.5, 0.5, 0.5));
        directionalLight->setSpecularColour(Ogre::ColourValue(0.0, 0.0, 0.0));
        directionalLight->setDirection(Ogre::Vector3(0, 1, 0));
        // auto fontManager = std::make_unique<Ogre::FontManager>();

        // Initialize resources.
        Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
          "./engine/system/", "FileSystem"
        );
        Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
          "./game/audio/", "FileSystem", "AUDIO"
        );
        Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
          "./game/field/maps/", "FileSystem", "FIELDS", true
        );
        Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
          "./engine/fonts/", "FileSystem", "FONTS"
        );
        Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
          "./game/ui/fonts/", "FileSystem", "FONTS"
        );
        Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
          "./game/kernel/", "FileSystem", "GAMEDATA"
        );
        Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
          "./engine/images/", "FileSystem", "IMAGES", true
        );
        Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
          "./game/ui/images/", "FileSystem", "IMAGES", true
        );
        Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
          "./game/battle/images/", "FileSystem", "IMAGES", true
        );
        Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
          "./game/field/models/", "FileSystem", "FIELD_MODELS"
        );
        Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
          "./game/world/models/", "FileSystem", "WORLD_MODELS", true
        );
        Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
          "./game/battle/models/", "FileSystem", "BATTLE_MODELS", true
        );
        Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
          "./game/minigame/highway/", "FileSystem", "MINIGAME_MODELS"
        );
        Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
          "./game/minigame/snowboard/", "FileSystem", "MINIGAME_MODELS"
        );
        Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
          "./game/minigame/chocobo/", "FileSystem", "MINIGAME_MODELS"
        );
        Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
          "./engine/ui/", "FileSystem", "SCREENS"
        );
        Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
          "./engine/scripts/", "FileSystem", "SCRIPTS"
        );
        Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
          "./engine/system/", "FileSystem", "SYSTEM"
        );
        Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
          "./engine/texts/", "FileSystem", "TEXTS"
        );
        Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
          "./game/world/maps/", "FileSystem", "WORLD_MAP"
        );
        Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
          "./game/world/textures/", "FileSystem", "WORLD_MAP"
        );
        Ogre::ResourceGroupManager::getSingleton().initialiseAllResourceGroups();

        // Initialize it before console because it may use it
        auto config_var_manager = std::make_unique<ConfigVarHandler>();
        auto config_cmd_manager = std::make_unique<ConfigCmdHandler>();
        auto debug_draw = std::make_unique<DebugDraw>();

        // Initialize before GameFrameListener, but after ConfigCmdManager
        auto input_manager = std::make_unique<InputManager>();

        auto audio_manager = std::make_unique<AudioManager>();

        auto savemap_manager = std::make_unique<SavemapHandler>();

        // Create this earlier than DisplayFrameListener cause it can fire
        // events there
        auto camera_manager = std::make_unique<CameraManager>();
#ifdef __ANDROID__
        VGears::AndroidApp::UseShaderGenerator(camera_manager->getViewport());
#endif
        auto text_manager = std::make_unique<TextHandler>();
        auto ui_manager = std::make_unique<UiManager>();
        auto dialogs_manager = std::make_unique<DialogsManager>();
        auto entity_manager = std::make_unique<EntityManager>();
        auto battle_manager = std::make_unique<BattleManager>();
        auto console = std::make_unique<Console>();
        auto worldMapModule = std::make_unique<VGears::WorldmapModule>();
        auto highway_module = std::make_unique<VGears::HighwayModule>();
        auto snowboard_module = std::make_unique<VGears::SnowboardModule>();
        auto submarine_module = std::make_unique<VGears::SubmarineModule>();
        auto chocobo_module = std::make_unique<VGears::ChocoboModule>();

        // Initialize after game managers because it attaches them to script.
        auto script_manager = std::make_unique<ScriptManager>(
          std::vector<ScriptManager::ModuleBinder>{
            &BindBattleModule, &VGears::BindWorldmapModule, &VGears::BindMinigameModule
          }
        );

        // Set base listener for usual game modules.
        auto frame_listener = std::make_unique<GameFrameListener>(window);
        root->addFrameListener(frame_listener.get());

        // Execute the configuration file to locad values.
        ConfigFile config;
        config.Execute("./user/config.cfg");
        input_manager->EnsureDefaultGameEvents();
        // The keys of the configuration file are the default ones.
        input_manager->SnapshotDefaultGameEvents();
        // Controller settings chosen by the player, if any. They replace the default keys.
        {
            std::ifstream controls("./user/controls.cfg");
            if (controls.good()) config.Execute("./user/controls.cfg");
        }
        // Display mode chosen by the player, if any.
        {
            std::ifstream display("./user/display.cfg");
            if (display.good()) config.Execute("./user/display.cfg");
        }

        // Initialize UID and run it's scripts.
        ui_manager->Initialise();
        dialogs_manager->Initialise();

        // Run application loop
        VGears::g_ApplicationState = VGears::G_GAME;
#ifdef __ANDROID__
        VGears::AndroidApp::RunLoop(root);
#else
        root->startRendering();
#endif

        // System modules
        // Thes must be removed first cause this can fire events to console.
        root->removeFrameListener(frame_listener.get());

        // Must be destroyed before the script manager.
        entity_manager.reset();
        battle_manager.reset();
        ui_manager.reset();
        script_manager.reset();
    }
    catch (const std::runtime_error& ex){
        std::cout << "std::runtime_error thrown: " << ex.what() << std::endl;
    }
    catch (const Ogre::Exception& ex){
        std::cout << "Ogre::Exception thrown: " << ex.what() << std::endl;
    }
    return 0;
}
