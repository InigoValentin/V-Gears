# Android port

Status (branch `feature/android`): the engine cross-compiles for `arm64-v8a` as `libv-gears.so`, a NativeActivity (no Java
code) that is packaged into an APK. **It has not been run yet**: there is no device or emulator on the development machine,
so the activity, the GLES 3 window and the data directory are untested.

What is there: `src/app/AndroidApp.cpp` (`android_main`, lifecycle, the loop, key and gamepad mapping, touch as the mouse),
the Android branch of `Application::initOgre` (static GLES2 and STBI plugins, no configuration dialog, window from the
activity), `android/AndroidManifest.xml` and `android/build-apk.sh`. The game data is read from the app's files directory,
`Android/data/org.vgears.engine/files/`: copy the folders of an installed `~/.v-gears` (`engine`, `game`, `user`, `data`)
there. Not done: touch controls on the screen (touch only moves the mouse), checking the shaders for GLES, performance.

Build:

```bash
android/build-deps.sh            # libraries into build-android/deps/prefix/arm64-v8a (once)
P=$PWD/build-android/deps/prefix/arm64-v8a
cmake -S . -B build-android/engine -G Ninja -DCMAKE_TOOLCHAIN_FILE=/usr/lib/android-ndk/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 -DBUILD_INSTALLER=OFF -DUSE_COTIRE=OFF \
  -DUSE_DETERMINISTIC_FALLBACKS=OFF -DCMAKE_PREFIX_PATH=$P -DCMAKE_FIND_ROOT_PATH=$P -DOGRE_ROOT=$P
cmake --build build-android/engine --target v-gears
android/build-apk.sh             # build-android/apk/v-gears.apk, signed with the debug key
adb install -r build-android/apk/v-gears.apk
adb logcat -s V-Gears            # the log of the activity; the engine's own log is logs/ in the files directory
```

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
