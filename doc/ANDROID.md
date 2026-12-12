# Android port

Status (branch `feature/android`): the engine runs on a phone (arm64, OpenGL ES 3.2) as a NativeActivity packaged into an APK.
New Game, the fields, battles, the menus, the world map, sound and music have been played on a device. Done: `src/app/AndroidApp.cpp`
(`android_main`, lifecycle, the loop, key and gamepad mapping, touch as the mouse), the Android branch of `Application::initOgre`
(static GLES2 and STBI plugins, no configuration dialog, window from the activity, 24 bit depth buffer), `android/AndroidManifest.xml`,
`android/build-apk.sh`, and GLSL ES shaders (`QuadShaders`) for what the engine drew with the fixed pipeline: field background tiles,
interface sprites and text, screen fades and movies. When the activity ends the process exits
with `_exit(0)`, because the engine can't start twice in one process.

The installer has a "Copy to Android" button next to "Verify install" (`AndroidCopyDialog`, `steps/AndroidCopy`): it looks for `adb` and a phone,
explains how to install adb and enable USB debugging if they are not there, and pushes the installation (and the shader library) to the folder of the app
with `adb push`. The APK must be installed on the phone first (the installer doesn't install it), and the app opened once so it creates its folder; the window
says so and disables the copy while the app is not installed. The command line does the same with
`v-gears-installer --copy-to-android [--output <dir>] [--device <serial>] [--package <name>] [--no-user]`: `--device` when more than one phone is connected,
`--package` when both the release and the debug app are installed (the window shows a dropdown then), `--no-user` to leave the settings and saved games out.
Each app has its own data folder, so each needs its own copy (about 2 GB).

adb copies as the user `shell`, and on some phones (seen on Android 16, not on Android 15) the app can't use files and folders of another user:
it stopped with "Permission denied" creating its directories. The installer opens the permissions of everything it copies when the copy ends (`chmod -R 777` of the
items, and `chmod 777` of the folders that hold them, like `game/`).

Without the game data (no `engine` and `game` folders there) the app shows a message that says to install the data from a computer, drawn without the engine
(`AndroidMessage.cpp`: the pixels of the window and FreeType with a font of the system), instead of closing at once.

The game data is read from the app's files directory, `Android/data/<package>/files/` (`com.inigovalentin.vgears` for the release app,
`com.inigovalentin.vgears.debug` for the debug one): copy the folders of an installed
`~/.v-gears` (`engine`, `game`, `user`, `defaults`, and `plugins.cfg`, `resources.cfg`, `install.info`) there with `adb push`, and
`data/engine/rtshaderlib` of the repository too (see below). The configuration files of the desktop are used as they are: `user/controls.cfg`
remaps the keys for a keyboard, and the touch controls follow it. A `camera_free true` in `config.cfg` must not be there: it stops the 2D
scroll from moving the models (loading a field turns it off now).

Touch controls (`src/app/AndroidTouchControls.cpp`) are drawn over the whole window after the game: a stick that appears under
the left thumb, grey buttons with a letter (A confirm, C cancel, M menu, E extra), run, L1/R1, L2/R2 (on top of L1/R1, with << and >>), start and select. As the game is 4:3, they are placed in the black bars at the sides of the screen: L2, L1 and the debug button on the left, and on the right R2, R1, select and start in a column, run and the four buttons (scaled down on narrow screens). While the console is open an on-screen keyboard is drawn under it (letters, digits and symbols, shift, delete, tab, cursor arrows, enter, close): the keyboard of Android can't be used, as the app has no Java code to give its view a text input. They press the keys the game has bound to its events (`CONFIRM`, `CANCEL`, `MENU`, `EXTRA`, `run`,
`L1`, `R1`, `L2`, `R2`, `START`, `SELECT`, `Up`...), so the bindings of `user/controls.cfg` are followed. A gamepad hides them, a touch shows them
again. The game is shown in the 4:3 area of the window, as on the desktop. The system bars are hidden.

Debug keys: the "DBG" button next to L1 shows a panel of buttons at the top of the screen, named by what they do (CONS, SPD+, FPS, WALK, END,
WIN...), in three rows: general tools (blue), overlays (yellow) and tools of the game (orange). The last row shows only the ones that apply to the
running module (field, battle or world map, as in `doc/DEBUG_KEYS.md`). A button sends the key combination of its debug key through the same
keyboard of the engine (`AndroidTouchControls::PressDebugKey`), so `DebugKeys` is not changed. The overlays and notices of the debug keys are drawn
by `DebugDraw` as on the desktop (see below).

The materials of the 3D models and of the world map are fixed-function, so on Android Ogre's RTSS shader generator makes their shaders
(GLSL ES, set up in `AndroidApp::InitialiseShaderGenerator`). It needs its library in `data/engine/rtshaderlib` on the device:
`adb push data/engine/rtshaderlib /sdcard/Android/data/com.inigovalentin.vgears/files/engine/`. To read the shaders it generates, call
`ShaderGenerator::setShaderCachePath("./rtss/")` and create that folder in the files directory.

Things OpenGL ES doesn't accept, and what was done:

- `DebugDraw` (the overlays of the debug keys: text, walkmesh, triggers, entities, grid...) has shaders too: the lines, quads and letters of the
  screen use the ones of `QuadShaders`, and the lines and triangles of the scene have `QuadShaders::Apply3d` / `Use3d`, which pass the matrix
  by hand because the objects are not drawn by the scene manager.
- No fixed pipeline: the quads of the background, the interface and the fades have their own shaders; everything else goes through the RTSS.
- Textures that are created in code must be RGBA (`PF_BYTE_RGBA`): BGRA (`PF_A8R8G8B8`) can't be uploaded, and the texture stays empty and black.
  The world map textures were all black because of this. PNG textures are loaded as RGBA already.
- Depth: the window asks for a 24 bit buffer (`maxDepthBufferSize`, the default is 16), and the battle camera has a near plane of 0.05
  (`CameraManager`); with 0.001 the far parts of the models are hidden by the floor. Fields and the world map keep 0.001.
- OIS has no Android backend, see below.

Movies and saving and loading work on a device. The log of the activity (`adb logcat -s V-Gears`) has a line every 5 seconds with the frames per second, the time of a frame, the time the thread worked in it (without
the wait for the vsync), the slowest frame, and the batches and triangles. On a phone with a Snapdragon 845 and a 60 Hz screen the title, a field, a battle and the world map
run at 60 fps; the work of a frame is 8 ms in a field and 12 ms in a battle or the world map (a limit break 12-13 ms; Bahamut 12 ms, with one frame of 69 ms the first
time it is used, when its textures load: they are not preloaded, as there are too many summons and effects). A phone with a 90 Hz screen (Android 16) runs at 90 fps.

The world map sky and vehicles work. When the app goes to the background the frames stop, the sound output is paused (`AudioManager::SetOutputPaused`, with
`alcDevicePauseSOFT`) and, when it comes back, the frame timer is reset so the time spent away doesn't make the game jump ahead; fields, battles and the world map were
tested with it. If Android kills the app in the background, the game starts again from the title (there is no saved state).

Not done or not checked: battery use, and the heavier summons (Bahamut ZERO, Knights of the Round...), which are a bit slow. The menus are used with the same touch buttons
as the rest of the game: touching the entries directly is not planned.

Build:

```bash
android/build-deps.sh            # libraries into build-android/deps/prefix/arm64-v8a (once)
P=$PWD/build-android/deps/prefix/arm64-v8a
cmake -S . -B build-android/engine -G Ninja -DCMAKE_TOOLCHAIN_FILE=/usr/lib/android-ndk/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 -DBUILD_INSTALLER=OFF -DUSE_COTIRE=OFF \
  -DUSE_DETERMINISTIC_FALLBACKS=OFF -DCMAKE_PREFIX_PATH=$P -DCMAKE_FIND_ROOT_PATH=$P -DOGRE_ROOT=$P
cmake --build build-android/engine --target v-gears
android/build-apk.sh             # build-android/apk/debug/v-gears.apk, signed with the debug key (--release: see below)
adb install -r build-android/apk/debug/v-gears.apk
adb logcat -s V-Gears            # the log of the activity; the engine's own log is logs/ in the files directory
```

`android/build-apk.sh` builds the debug APK into `build-android/apk/debug/`: it is signed with the debug key and has the package
`com.inigovalentin.vgears.debug` and the name "V-Gears (debug)", so it can be installed next to the release app (each has its own data folder).
`android/build-apk.sh --release` builds `build-android/apk/release/v-gears-X.Y.Z-android-arm64.apk` and its `.sha256`, with the package
`com.inigovalentin.vgears`, signed with the release key: `~/.android/vgears-release.keystore`, alias `vgears` (or `VGEARS_RELEASE_KEYSTORE`,
`VGEARS_KEY_ALIAS`); it asks for the password, or reads `VGEARS_KEYSTORE_PASS`, `VGEARS_KEY_PASS`. Debug and release builds don't delete each other.
The version name is the one of `CMakeLists.txt` and the version code is `major*10000 + minor*100 + patch`. An app can only be updated by an APK
signed with the same key, so a debug-signed app can't be updated by a release one (uninstall it first, which deletes its data), and the release keystore
must be kept safe and never committed. The release skill (`.claude/skills/release`) builds and publishes the APK.

`build-apk.sh` needs the Debian packages `aapt`/`android-sdk-build-tools`, `apksigner`, `zipalign` and a JDK, and an `android.jar`
of a platform: Debian's `aapt2` can't read the one of API 35, so the script uses `build-android/platform-30` (extract
`android-11/android.jar` from `https://dl.google.com/android/repository/platform-30_r03.zip`).

Input: OIS has no Android backend, so `android/ois` has its headers and a keyboard, mouse and input manager (`OISAndroid.h`) that
the activity feeds with `VGears::AndroidInput::Inject...`. The engine code is unchanged.

## Goal of the first milestone

Cross-compile the engine (`v-gears`, without the installer) and all its libraries for Android `arm64-v8a` with the
NDK and CMake. No running app is required yet. The game data is installed on a PC with the existing installer and
copied to the device, so the installer (Qt GUI, FFmpeg, TiMidity, libx86emu) stays desktop-only.

## What the engine uses, and what it means on Android

| Dependency | Used for | On Android |
| --- | --- | --- |
| Ogre 1.12 (`OgreMain`, Overlay, `RenderSystem_GL`) | Rendering, resources | Build Ogre for Android with `RenderSystem_GLES2` (it also gives GLES 3), static plugins, no Qt. `data/plugins*.cfg` and `OgreBase` name `RenderSystem_GL`, so the render system must be chosen per platform. |
| OIS (10 includes: `InputManager`, `DebugKeys`, `Console`, `main`, `GameFrameListener`, ...) | Keyboard, mouse, gamepad | OIS has no Android backend. Input has to go through an abstraction: touch and the Android gamepad events from `AInputEvent`, or Ogre's `InputContext`/SDL2. Needs a new layer behind `InputManager`. |
| OpenAL + libvorbis (`FindOpenAL`, `FindOggVorbis`) | Sound and music | OpenAL Soft builds for Android (OpenSL ES or AAudio backend). libvorbis and libogg cross-compile as they are. |
| LuaJIT | Scripts | LuaJIT builds for arm64 Android (needs the NDK clang, and `-fPIC`; no JIT restrictions on non-iOS). The `pkg-config` lookup in the root `CMakeLists.txt` must be bypassed with `VGEARS_LUAJIT_*`. sol2 is header-only. |
| TinyXML | Maps, UI, configuration | Cross-compiles as is. |
| Boost (`filesystem`, `thread`, `format`, `algorithm`, `intrusive_ptr`) | Everywhere | Boost has Android builds, but `filesystem` and `thread` could be replaced by `std::filesystem` and `std::thread` over time. Header-only parts need nothing. |
| libarchive | Reading the game disks (`DiskExtractor`, `DiskIdentifier`, `DiskVideoExtractor`) | Installer only, so not needed on Android. |
| X11 (`Xlib.h`, `Xatom.h`, one file) | Window handling on Linux | Guard with the platform (`#ifdef __linux__ && !__ANDROID__`). |
| Qt (installer only) | Installer GUI | Not built on Android. |
| `~/.v-gears` (`DataDirectory`) | Data, saves, config | Use the app's own storage: `getExternalFilesDir()` (shared with a PC over USB) or an `--data-dir` given by the activity. `DataDirectory.cpp` needs an Android branch. |

## Pieces to write

1. **Build**: a CMake path for the NDK toolchain (`-DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK/build/cmake/android.toolchain.cmake`,
   `-DANDROID_ABI=arm64-v8a`, `-DANDROID_PLATFORM=android-26`) that skips `BUILD_INSTALLER`, the Qt lookups, the Linux
   package rules and the `/usr/lib` search paths of `src/CMakeLists.txt` (`USE_DETERMINISTIC_FALLBACKS` must be
   OFF there, or the paths must not point at the host), and builds the engine as a shared library `libvgears_app.so`.
2. **Third-party build**: a script in `android/` that builds Ogre, OpenAL Soft, libvorbis/libogg, LuaJIT, TinyXML and Boost
   for arm64 into one prefix, passed to CMake as `CMAKE_FIND_ROOT_PATH`.
3. **Activity**: a minimal `NativeActivity`/Gradle project that loads the library, creates the EGL window with Ogre, sets the
   data directory and forwards the lifecycle (pause, resume, window lost). Ogre has an Android sample to follow
   (`Samples/Browser` and `OgreAndroidBridge`).
4. **Window and loop**: `Application`/`main.cpp` own the Ogre window and the frame loop; on Android the loop is driven by the
   activity (`android_main` with `android_native_app_glue`) and the window can be lost and created again, so the render
   window and the GPU resources must be recreated on resume.
5. **Input**: touch controls (a virtual stick and buttons for confirm, cancel, menu, switch) and a gamepad, mapped to
   the same actions the keyboard gives. Debug keys and the console stay desktop-only.
6. **Shaders and textures**: the engine's materials and GLSL must be checked for GLES (precision qualifiers, `#version 300 es`,
   no `gl_FragData` and so on). Textures are PNG (`Codec_STBI`); check the sizes against the GLES limits and the memory of a phone.
7. **Data and size**: the installed game is large. Test with the data copied to `Android/data/<app id>/files/`.

## Order of work

1. Install the SDK and NDK (not installed on the development machine yet) and check that `cmake` finds the toolchain.
2. Cross-build the third-party libraries (item 2 above) and the engine library, fixing the platform code that stops
   the build (X11, OIS, paths).
3. Run the engine with a stub input on an emulator to the begin menu.
4. Touch and gamepad input, lifecycle, storage.
5. Performance and battery (the field and battle scenes) on a real device.

## Open questions

- Minimum Android version and ABIs (`arm64-v8a` only is proposed).
- Whether to use Ogre's SDL2 window and input (one path for Android and desktop) instead of OIS everywhere, or to keep
  OIS on the desktop and add an Android input backend.
- How the app finds the data: a fixed folder, a picker (storage access framework), or the app's own files directory.
