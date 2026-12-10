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
#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <thread>
#include <unistd.h>
#include <string>
#include <android/configuration.h>
#include <android/input.h>
#include <android/keycodes.h>
#include <android/log.h>
#include <android/native_window.h>
#include <android_native_app_glue.h>
#include <EGL/egl.h>
#include <OgreLogManager.h>
#include <OgreMaterialManager.h>
#include <OgreResourceGroupManager.h>
#include <OgreStringConverter.h>
#include <OgreTechnique.h>
#include <OgreShaderGenerator.h>
#include <OgreAndroidEGLWindow.h>
#include <memory>
#include <jni.h>
#include "app/AndroidApp.h"
#include "engine/audio/AudioManager.h"
#include "app/AndroidMessage.h"
#include "app/AndroidTouchControls.h"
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

            // The controls of the touch screen. Created with the render window, and removed when the loop ends.
            std::unique_ptr<AndroidTouchControls> g_controls;

            /**
             * Hides the bars of the system (navigation and status) and lets the window use the area of the screen
             * cutout, as a game that fills the screen does. The system can show them again (a swipe from the edge),
             * and this is called when the window gets the focus again.
             */
            void SetImmersive(){
                if (g_app == nullptr) return;
                JavaVM* vm = g_app->activity->vm;
                JNIEnv* env = nullptr;
                if (vm->AttachCurrentThread(&env, nullptr) != JNI_OK || env == nullptr) return;
                jobject activity = g_app->activity->clazz;
                jclass activity_class = env->GetObjectClass(activity);
                jobject window = env->CallObjectMethod(
                  activity, env->GetMethodID(activity_class, "getWindow", "()Landroid/view/Window;")
                );
                jclass window_class = env->GetObjectClass(window);
                jobject decor = env->CallObjectMethod(
                  window, env->GetMethodID(window_class, "getDecorView", "()Landroid/view/View;")
                );
                jclass view_class = env->GetObjectClass(decor);
                // LAYOUT_STABLE | LAYOUT_HIDE_NAVIGATION | LAYOUT_FULLSCREEN | HIDE_NAVIGATION | FULLSCREEN | IMMERSIVE_STICKY
                env->CallVoidMethod(decor, env->GetMethodID(view_class, "setSystemUiVisibility", "(I)V"), 0x1706);
                // LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES.
                jobject attributes = env->CallObjectMethod(
                  window, env->GetMethodID(window_class, "getAttributes", "()Landroid/view/WindowManager$LayoutParams;")
                );
                jclass attributes_class = env->GetObjectClass(attributes);
                jfieldID cutout = env->GetFieldID(attributes_class, "layoutInDisplayCutoutMode", "I");
                if (cutout != nullptr){
                    env->SetIntField(attributes, cutout, 1);
                    env->CallVoidMethod(
                      window, env->GetMethodID(window_class, "setAttributes", "(Landroid/view/WindowManager$LayoutParams;)V"),
                      attributes
                    );
                }
                if (env->ExceptionCheck()){
                    env->ExceptionDescribe();
                    env->ExceptionClear();
                }
            }

            // The callback of the glue for the focus of the window, which runs in the thread of the interface.
            void (*g_glue_focus_changed)(ANativeActivity*, int) = nullptr;

            /**
             * Called by the system, in the thread of the interface (the views can only be changed there), when the
             * window gets or loses the focus.
             */
            void OnFocusChanged(ANativeActivity* activity, int focused){
                if (g_glue_focus_changed != nullptr) g_glue_focus_changed(activity, focused);
                if (focused != 0) SetImmersive();
            }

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
                    case AKEYCODE_BUTTON_L2: case AKEYCODE_MOVE_HOME: return OIS::KC_HOME;
                    case AKEYCODE_BUTTON_R2: case AKEYCODE_MOVE_END: return OIS::KC_END;
                    // Run: a click of a stick.
                    case AKEYCODE_BUTTON_THUMBL: case AKEYCODE_BUTTON_THUMBR: case AKEYCODE_Z: return OIS::KC_Z;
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
                const int32_t input_source = AInputEvent_getSource(event);
                // A gamepad takes the controls of the screen away.
                if (g_controls && (input_source & (AINPUT_SOURCE_GAMEPAD | AINPUT_SOURCE_JOYSTICK))
                  && AInputEvent_getType(event) != AINPUT_EVENT_TYPE_MOTION)
                    g_controls->SetVisible(false);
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
                    // Touch: the controls of the screen, which come back if a gamepad hid them.
                    if (g_controls){
                        g_controls->SetVisible(true);
                        return g_controls->HandleTouch(event) ? 1 : 0;
                    }
                    return 0;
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
                        if (g_controls) g_controls->ReleaseAll();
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
                        g_resumed = true;
                        break;
                    case APP_CMD_GAINED_FOCUS:
                        g_resumed = true;
                        break;
                    case APP_CMD_PAUSE:
                    case APP_CMD_LOST_FOCUS:
                        g_resumed = false;
                        if (g_controls) g_controls->ReleaseAll();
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

        namespace{

            /**
             * Makes the shader based technique of a material the first time a viewport asks for it.
             */
            class ShaderTechniqueResolver : public Ogre::MaterialManager::Listener{

                public:

                    Ogre::Technique* handleSchemeNotFound(
                      unsigned short, const Ogre::String& scheme_name, Ogre::Material* material, unsigned short,
                      const Ogre::Renderable*
                    ) override{
                        if (scheme_name != Ogre::RTShader::ShaderGenerator::DEFAULT_SCHEME_NAME) return nullptr;
                        Ogre::RTShader::ShaderGenerator& generator = Ogre::RTShader::ShaderGenerator::getSingleton();
                        if (!generator.createShaderBasedTechnique(
                          *material, Ogre::MaterialManager::DEFAULT_SCHEME_NAME, scheme_name
                        )) return nullptr;
                        generator.validateMaterial(scheme_name, material->getName(), material->getGroup());
                        for (Ogre::Technique* technique : material->getTechniques()){
                            if (technique->getSchemeName() == scheme_name) return technique;
                        }
                        return nullptr;
                    }
            };

            ShaderTechniqueResolver g_resolver;
        }

        void InitialiseShaderGenerator(Ogre::SceneManager* scene_manager){
            Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
              "./engine/rtshaderlib/", "FileSystem", Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME
            );
            if (!Ogre::RTShader::ShaderGenerator::initialize()){
                VG_LOG("The Run-Time Shader System can't start");
                return;
            }
            Ogre::RTShader::ShaderGenerator& generator = Ogre::RTShader::ShaderGenerator::getSingleton();
            // The language is chosen from the platform when Ogre is built, and is not the one of the phone.
            generator.setTargetLanguage("glsles");
            generator.addSceneManager(scene_manager);
            Ogre::MaterialManager::getSingleton().addListener(&g_resolver);
        }

        void UseShaderGenerator(Ogre::Viewport* viewport){
            viewport->setMaterialScheme(Ogre::RTShader::ShaderGenerator::DEFAULT_SCHEME_NAME);
        }

        /// Writes in the log how many bits the depth and stencil buffers of the window have, which the device chooses.
        void LogDepthBits(){
            const EGLDisplay display = eglGetCurrentDisplay();
            const EGLContext context = eglGetCurrentContext();
            EGLint config_id = 0;
            if (display == EGL_NO_DISPLAY || context == EGL_NO_CONTEXT
              || !eglQueryContext(display, context, EGL_CONFIG_ID, &config_id)) return;
            const EGLint attributes[] = {EGL_CONFIG_ID, config_id, EGL_NONE};
            EGLConfig config;
            EGLint count = 0;
            if (!eglChooseConfig(display, attributes, &config, 1, &count) || count < 1) return;
            EGLint depth = 0, stencil = 0;
            eglGetConfigAttrib(display, config, EGL_DEPTH_SIZE, &depth);
            eglGetConfigAttrib(display, config, EGL_STENCIL_SIZE, &stencil);
            Ogre::LogManager::getSingleton().logMessage(
              "Window depth buffer: " + std::to_string(depth) + " bits, stencil: " + std::to_string(stencil) + " bits"
            );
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
            // The default is a 16 bit depth buffer, too coarse for the near and far planes of the game: the tiles of the
            // fields far away were drawn over the models. The 24 bit ones come with 8 bits of stencil (Adreno), and Ogre
            // leaves out the configurations with more stencil than the maximum, which is 0 if it is not given.
            parameters["maxDepthBufferSize"] = "24";
            parameters["maxStencilBufferSize"] = "8";
            // Keeps the GL context when the surface is lost, so the resources don't have to be loaded again.
            parameters["preserveContext"] = "true";
            g_window = root->createRenderWindow(title, 0, 0, false, &parameters);
            g_has_surface = true;
            LogDepthBits();
            if (g_window != nullptr) g_controls = std::make_unique<AndroidTouchControls>(g_window);
            return g_window;
        }

        void RunLoop(Ogre::Root* root){
            VG_LOG("Running the frames");
            // Every few seconds the log says how fast the frames are: the frames per second, the time of a frame (the
            // vsync wait included) and the slowest one, and the batches and triangles of the last frame.
            using Clock = std::chrono::steady_clock;
            Clock::time_point report_start = Clock::now();
            Clock::time_point last_frame = report_start;
            int frames = 0;
            double slowest = 0;
            // The time the thread works, without the waits for the vsync.
            const auto thread_ms = [](){
                timespec time;
                clock_gettime(CLOCK_THREAD_CPUTIME_ID, &time);
                return time.tv_sec * 1000.0 + time.tv_nsec / 1e6;
            };
            double cpu_start = thread_ms();
            // True while the app is in the background: the sound is stopped there.
            bool in_background = false;
            while (PollMessages(true)){
                if (!g_has_surface || !g_resumed){
                    if (!in_background){
                        in_background = true;
                        if (AudioManager* audio = AudioManager::getSingletonPtr()) audio->SetOutputPaused(true);
                    }
                    // Time spent in the background is not a slow frame.
                    report_start = last_frame = Clock::now();
                    cpu_start = thread_ms();
                    frames = 0;
                    slowest = 0;
                    continue;
                }
                if (in_background){
                    in_background = false;
                    if (AudioManager* audio = AudioManager::getSingletonPtr()) audio->SetOutputPaused(false);
                    // The time in the background is not a frame: without this the game would jump ahead by it.
                    root->clearEventTimes();
                }
                const Clock::time_point now = Clock::now();
                const double frame_ms = std::chrono::duration<double, std::milli>(now - last_frame).count();
                last_frame = now;
                if (frames > 0) slowest = std::max(slowest, frame_ms);
                ++ frames;
                const double elapsed = std::chrono::duration<double>(now - report_start).count();
                if (elapsed >= 5.0 && g_window){
                    const Ogre::RenderTarget::FrameStats& stats = g_window->getStatistics();
                    VG_LOG(
                      "Frames: %.1f fps, %.1f ms each (%.1f ms of work), slowest %.1f ms, %zu batches, %zu triangles in the last",
                      frames / elapsed, 1000.0 * elapsed / frames, (thread_ms() - cpu_start) / frames, slowest,
                      stats.batchCount, stats.triangleCount
                    );
                    cpu_start = thread_ms();
                    report_start = now;
                    frames = 0;
                    slowest = 0;
                }
                // An error is logged here: the objects of the game are destroyed before the handler of main runs, and
                // they don't always survive an error.
                try{
                    if (!root->renderOneFrame()){
                        VG_LOG("The frame loop ended: the game asked to exit");
                        break;
                    }
                }
                catch (const Ogre::Exception& e){
                    VG_LOG("Ogre error in a frame: %s", e.getFullDescription().c_str());
                    break;
                }
                catch (const std::exception& e){
                    VG_LOG("Error in a frame: %s", e.what());
                    break;
                }
            }
            // Before the window is destroyed.
            g_controls.reset();
        }
    }
}

namespace{

    /**
     * Sends what the engine writes to the standard output and error (its messages, and the reasons it can't start) to
     * the log of Android, where nothing else shows them.
     */
    void ForwardOutputToLog(){
        static int pipes[2];
        if (pipe(pipes) != 0) return;
        setvbuf(stdout, nullptr, _IOLBF, 0);
        setvbuf(stderr, nullptr, _IONBF, 0);
        dup2(pipes[1], STDOUT_FILENO);
        dup2(pipes[1], STDERR_FILENO);
        std::thread([]{
            std::string line;
            char buffer[512];
            ssize_t count;
            while ((count = read(pipes[0], buffer, sizeof(buffer))) > 0){
                for (ssize_t i = 0; i < count; ++ i){
                    if (buffer[i] == '\n'){
                        VG_LOG("%s", line.c_str());
                        line.clear();
                    }
                    else line += buffer[i];
                }
            }
        }).detach();
    }
}

/**
 * Entry point of the native activity, in a thread of its own.
 *
 * @param app State of the activity.
 */
void android_main(android_app* app){
    ForwardOutputToLog();
    VGears::AndroidApp::g_app = app;
    app->onAppCmd = VGears::AndroidApp::OnCommand;
    app->onInputEvent = VGears::AndroidApp::OnInput;
    // The bars of the system are hidden when the window gets the focus.
    VGears::AndroidApp::g_glue_focus_changed = app->activity->callbacks->onWindowFocusChanged;
    app->activity->callbacks->onWindowFocusChanged = VGears::AndroidApp::OnFocusChanged;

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

    // Without the game the engine would stop at once and the app would close without a word: say what to do and wait.
    if (!VGears::AndroidApp::HasGameData(data_directory)){
        VG_LOG("No game data in %s", data_directory.c_str());
        const std::string title = "V-Gears has no game data";
        const std::string text =
          "The game files are not on this phone yet.\n\n"
          "Install the game on a computer with the V-Gears installer, connect the phone with a USB cable, and press "
          "\"Copy to Android\" in the installer (or run it with --copy-to-android). Then open V-Gears again.\n\n"
          "Folder of the data: " + data_directory;
        VGears::AndroidApp::g_resumed = true;
        do{
            // The window is drawn again when it comes back (rotation, the app opened again).
            if (VGears::AndroidApp::g_app->window != nullptr)
                VGears::AndroidApp::DrawMessage(VGears::AndroidApp::g_app->window, title, text);
        } while (VGears::AndroidApp::PollMessages(true));
        _exit(0);
    }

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
    // The engine can't be started twice in a process (its singletons and static lists are used once), and Android
    // keeps the process of a closed app: end it, so the next start is a clean one.
    // Time for the thread that sends the output of the engine to the log to write the last lines.
    usleep(300000);
    _exit(0);
}

#endif
