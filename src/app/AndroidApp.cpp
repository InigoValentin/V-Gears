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

#include <cmath>
#include <string>
#include <android/configuration.h>
#include <android/input.h>
#include <android/keycodes.h>
#include <android/log.h>
#include <android/native_window.h>
#include <android_native_app_glue.h>
#include <OgreStringConverter.h>
#include <OgreAndroidEGLWindow.h>
#include "app/AndroidApp.h"
#include "OISAndroid.h"

#define VG_LOG(...) __android_log_print(ANDROID_LOG_INFO, "V-Gears", __VA_ARGS__)

/**
 * The main function of the game, in main.cpp.
 */
int VGearsMain(int argc, char* argv[]);

namespace VGears{
    namespace AndroidApp{

        namespace{

            android_app* g_app = nullptr;
            AConfiguration* g_config = nullptr;
            Ogre::RenderWindow* g_window = nullptr;

            // True while the activity has a window to draw in.
            bool g_has_surface = false;

            // The engine only draws when it has a surface and the app is in the foreground.
            bool g_resumed = false;

            /**
             * The key of the engine for a key or button of Android.
             *
             * The engine is controlled with the keyboard, and the default controls of the game are bound to these
             * keys. A gamepad has its buttons put on them.
             */
            OIS::KeyCode MapKey(int32_t code){
                switch (code){
                    case AKEYCODE_DPAD_UP: return OIS::KC_UP;
                    case AKEYCODE_DPAD_DOWN: return OIS::KC_DOWN;
                    case AKEYCODE_DPAD_LEFT: return OIS::KC_LEFT;
                    case AKEYCODE_DPAD_RIGHT: return OIS::KC_RIGHT;
                    case AKEYCODE_ENTER: case AKEYCODE_NUMPAD_ENTER: case AKEYCODE_DPAD_CENTER:
                    case AKEYCODE_BUTTON_A:
                        return OIS::KC_RETURN;
                    case AKEYCODE_SPACE: return OIS::KC_SPACE;
                    // The back button and the gamepad's B cancel.
                    case AKEYCODE_BACK: case AKEYCODE_ESCAPE: case AKEYCODE_BUTTON_B:
                        return OIS::KC_ESCAPE;
                    case AKEYCODE_BUTTON_X: case AKEYCODE_M: return OIS::KC_M;
                    case AKEYCODE_BUTTON_Y: case AKEYCODE_DEL: return OIS::KC_BACK;
                    case AKEYCODE_BUTTON_START: return OIS::KC_P;
                    case AKEYCODE_BUTTON_SELECT: return OIS::KC_V;
                    case AKEYCODE_BUTTON_L1: case AKEYCODE_PAGE_UP: return OIS::KC_PGUP;
                    case AKEYCODE_BUTTON_R1: case AKEYCODE_PAGE_DOWN: return OIS::KC_PGDOWN;
                    // Run.
                    case AKEYCODE_BUTTON_R2: case AKEYCODE_BUTTON_L2: case AKEYCODE_Z: return OIS::KC_Z;
                    default: return OIS::KC_UNASSIGNED;
                }
            }

            /**
             * Presses or releases the arrows as the stick and the d-pad of a gamepad are moved.
             */
            void HandleAxes(AInputEvent* event){
                static bool up = false, down = false, left = false, right = false;
                float x = AMotionEvent_getAxisValue(event, AMOTION_EVENT_AXIS_X, 0);
                float y = AMotionEvent_getAxisValue(event, AMOTION_EVENT_AXIS_Y, 0);
                const float hat_x = AMotionEvent_getAxisValue(event, AMOTION_EVENT_AXIS_HAT_X, 0);
                const float hat_y = AMotionEvent_getAxisValue(event, AMOTION_EVENT_AXIS_HAT_Y, 0);
                if (std::fabs(hat_x) > std::fabs(x)) x = hat_x;
                if (std::fabs(hat_y) > std::fabs(y)) y = hat_y;
                const float limit = 0.5f;
                auto update = [](bool& state, bool now, OIS::KeyCode key){
                    if (state != now){
                        state = now;
                        AndroidInput::InjectKey(key, now);
                    }
                };
                update(up, y < -limit, OIS::KC_UP);
                update(down, y > limit, OIS::KC_DOWN);
                update(left, x < -limit, OIS::KC_LEFT);
                update(right, x > limit, OIS::KC_RIGHT);
            }

            int32_t OnInput(android_app*, AInputEvent* event){
                if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_KEY){
                    const OIS::KeyCode key = MapKey(AKeyEvent_getKeyCode(event));
                    if (key == OIS::KC_UNASSIGNED) return 0;
                    const int32_t action = AKeyEvent_getAction(event);
                    if (action == AKEY_EVENT_ACTION_DOWN){
                        // Key repeats of Android are not key presses.
                        if (AKeyEvent_getRepeatCount(event) == 0) AndroidInput::InjectKey(key, true);
                    }
                    else if (action == AKEY_EVENT_ACTION_UP) AndroidInput::InjectKey(key, false);
                    return 1;
                }
                if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_MOTION){
                    const int32_t source = AInputEvent_getSource(event);
                    if (source & (AINPUT_SOURCE_JOYSTICK | AINPUT_SOURCE_GAMEPAD)){
                        HandleAxes(event);
                        return 1;
                    }
                    // Touch, as the mouse.
                    AndroidInput::InjectPointerMove(
                      static_cast<int>(AMotionEvent_getX(event, 0)), static_cast<int>(AMotionEvent_getY(event, 0))
                    );
                    const int32_t action = AMotionEvent_getAction(event) & AMOTION_EVENT_ACTION_MASK;
                    if (action == AMOTION_EVENT_ACTION_DOWN) AndroidInput::InjectPointerButton(OIS::MB_Left, true);
                    else if (action == AMOTION_EVENT_ACTION_UP || action == AMOTION_EVENT_ACTION_CANCEL)
                        AndroidInput::InjectPointerButton(OIS::MB_Left, false);
                    return 1;
                }
                return 0;
            }

            Ogre::AndroidEGLWindow* EglWindow(){
                return g_window ? dynamic_cast<Ogre::AndroidEGLWindow*>(g_window) : nullptr;
            }

            void OnCommand(android_app* app, int32_t command){
                switch (command){
                    case APP_CMD_INIT_WINDOW:
                        // The first window is used when the render window is created. A later one is a new surface
                        // for the same window: the app came back from the background.
                        g_has_surface = app->window != nullptr;
                        if (app->window != nullptr){
                            AndroidInput::SetScreenSize(
                              ANativeWindow_getWidth(app->window), ANativeWindow_getHeight(app->window)
                            );
                            if (Ogre::AndroidEGLWindow* window = EglWindow()){
                                window->_notifySurfaceCreated(app->window, g_config);
                                g_window->windowMovedOrResized();
                            }
                        }
                        break;
                    case APP_CMD_TERM_WINDOW:
                        g_has_surface = false;
                        if (Ogre::AndroidEGLWindow* window = EglWindow()) window->_notifySurfaceDestroyed();
                        break;
                    case APP_CMD_WINDOW_RESIZED:
                    case APP_CMD_CONFIG_CHANGED:
                        if (app->window != nullptr)
                            AndroidInput::SetScreenSize(
                              ANativeWindow_getWidth(app->window), ANativeWindow_getHeight(app->window)
                            );
                        if (g_has_surface && g_window) g_window->windowMovedOrResized();
                        break;
                    case APP_CMD_RESUME:
                    case APP_CMD_GAINED_FOCUS:
                        g_resumed = true;
                        break;
                    case APP_CMD_PAUSE:
                    case APP_CMD_LOST_FOCUS:
                        g_resumed = false;
                        break;
                    default:
                        break;
                }
            }

            /**
             * Reads the pending messages of the system. Blocks while the app has nothing to draw.
             *
             * @param block If true, waits for a message when there is no surface or the app is paused.
             * @return False if the activity is being closed.
             */
            bool PollMessages(bool block){
                const bool wait = block && (!g_has_surface || !g_resumed);
                int events;
                android_poll_source* source;
                while (ALooper_pollOnce(wait ? -1 : 0, nullptr, &events, reinterpret_cast<void**>(&source)) >= 0){
                    if (source != nullptr) source->process(g_app, source);
                    if (g_app->destroyRequested != 0) return false;
                    // After the first message the others are read without waiting.
                    if (!wait) continue;
                    break;
                }
                return g_app->destroyRequested == 0;
            }
        }

        Ogre::RenderWindow* CreateRenderWindow(Ogre::Root* root, const std::string& title){
            if (g_app == nullptr || g_app->window == nullptr) return nullptr;
            if (g_config == nullptr){
                g_config = AConfiguration_new();
                AConfiguration_fromAssetManager(g_config, g_app->activity->assetManager);
            }
            Ogre::NameValuePairList parameters;
            parameters["externalWindowHandle"] = Ogre::StringConverter::toString(
              reinterpret_cast<size_t>(g_app->window)
            );
            parameters["androidConfig"] = Ogre::StringConverter::toString(reinterpret_cast<size_t>(g_config));
            // Keeps the GL context when the surface is lost, so the resources don't have to be loaded again.
            parameters["preserveContext"] = "true";
            g_window = root->createRenderWindow(title, 0, 0, false, &parameters);
            g_has_surface = true;
            return g_window;
        }

        void RunLoop(Ogre::Root* root){
            VG_LOG("Running the frames");
            while (PollMessages(true)){
                if (!g_has_surface || !g_resumed) continue;
                if (!root->renderOneFrame()) break;
            }
        }
    }
}

/**
 * Entry point of the native activity, in a thread of its own.
 *
 * @param app State of the activity.
 */
void android_main(android_app* app){
    VGears::AndroidApp::g_app = app;
    app->onAppCmd = VGears::AndroidApp::OnCommand;
    app->onInputEvent = VGears::AndroidApp::OnInput;

    // The window is needed before Ogre starts.
    while (app->window == nullptr){
        if (!VGears::AndroidApp::PollMessages(true)){
            VG_LOG("Closed before the window was created");
            return;
        }
    }
    VGears::AndroidApp::g_has_surface = true;
    VGears::AndroidApp::g_resumed = true;
    VGears::AndroidInput::SetScreenSize(ANativeWindow_getWidth(app->window), ANativeWindow_getHeight(app->window));

    // The game data is in the files directory of the app that is shared with a computer:
    // Android/data/<app id>/files. Without it, the internal one.
    std::string data_directory;
    if (app->activity->externalDataPath != nullptr) data_directory = app->activity->externalDataPath;
    else data_directory = app->activity->internalDataPath;
    VG_LOG("Data directory: %s", data_directory.c_str());

    std::string argument_name("--data-dir");
    std::string program("v-gears");
    char* argv[] = {&program[0], &argument_name[0], &data_directory[0], nullptr};
    try{
        VGearsMain(3, argv);
    }
    catch (const std::exception& e){
        VG_LOG("V-Gears stopped: %s", e.what());
    }
    ANativeActivity_finish(app->activity);
    // The glue closes the thread when the activity is destroyed: wait for that, reading its messages.
    VGears::AndroidApp::g_resumed = false;
    while (VGears::AndroidApp::PollMessages(true)){}
}

#endif
