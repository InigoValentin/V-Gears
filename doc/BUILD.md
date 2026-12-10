# <picture><source media="(prefers-color-scheme: dark)" srcset="../logo/doc/v-gears-alt.png"/><img src="../logo/doc/v-gears.png" alt="V-Gears" width="50"/></picture> V-Gears Building Guide

## Install dependencies

If you are running Debian (or derivates), you can install the required dependencies with:

```bash
sudo apt install git build-essential cmake qtbase5-dev zlib1g-dev libarchive-dev libogre-1.12-dev libois-dev libvorbis-dev libboost-dev libboost-program-options-dev libboost-test-dev libboost-filesystem-dev libboost-thread-dev libopenal-dev libtinyxml-dev libluajit-5.1-dev libx86emu-dev
```

This guide was checked on Debian forky/sid. Other releases and distributions may name some packages differently, especially `libogre-1.12-dev`.

To convert the sound effects, the music and the videos, the data installer also uses FFmpeg and TiMidity. They are not needed to build V-Gears, only to install the game data (see the [data installation guide](INSTALL_DATA.md "Install Data")).

```bash
sudo apt install ffmpeg timidity
```

## Get the code

Clone the repository and enter its directory. All the commands in this guide are run from there, which is called the project directory.

```bash
git clone https://github.com/InigoValentin/V-Gears.git
cd V-Gears
```

## Build using CMake

From the project directory, run these commands:

```bash
cmake -S . -B build
cmake --build build
```

If you want to speed it up (it can take several minutes, depending on your system), add `-j` to the second command to use multiple threads. For instance, `cmake --build build -j3` will use three cores for the compilation. The build uses a lot of memory, so on machines with little RAM, use a low number (`-j2`).

Once the build process finishes, you should have the following files (from the project directory):

- `build/bin/v-gears`, the engine executable.
- `build/bin/v-gears-installer`, the data installer.

If you add `-DCMAKE_BUILD_TYPE=Debug` to the first command, they are in `build/bin_debug/` instead.

The engine can be launched from anywhere: it finds its data directory (`~/.v-gears/` by default) and fills it from the `data/` folder of the repository the first time. See the [run guide](RUN.md "Run V-Gears") for details.

## Run the tests (optional)

The tests are not built by default: enable them with `-DBUILD_TESTS=ON`. It's best to use a separate build directory. From the project directory:

```bash
cmake -S . -B build-tests -DBUILD_TESTS=ON
cmake --build build-tests --target v-gears-tests v-gears-installer-tests
cd build-tests
ctest --output-on-failure
```

There are two test programs:

- `v-gears-tests`, the tests of the engine, the file formats, the data extractors of the installer and the script decompiler. It links the engine library, so it takes a while to build the first time, and it needs the same dependencies as V-Gears.
- `v-gears-installer-tests`, the tests of the installer logic (the option rules, the command line, the installation layout and record, the clean installation, the verifier, the log, the external tools and the movie camera data) and of the data directory and Ogre plugin lookup. It doesn't need the rest of the engine, so it builds quickly.

To build and run only one of them, pass just its name to `--target` and run it from the build directory, for example `./bin/v-gears-installer-tests`.

## Source layout

You don't need this to build V-Gears, only to change it.

| Directory | What's in it |
|--|--|
| `src/app/` | The entry point of the game, the application and the game loop. |
| `src/common/` | Files, logger, strings, types and other utilities used by all the programs. |
| `src/formats/` | Readers and writers of the file formats, by kind: `lgp/`, `field/`, `model/`, `texture/` and `worldmap/`. |
| `src/engine/` | The engine, by subsystem: `audio/`, `config/`, `entity/`, `graphics/`, `input/`, `particles/`, `save/`, `script/`, `ui/` and `xml/`. |
| `src/modules/` | The game modules: `battle/` and `worldmap/`. |
| `src/installer/` | The data installer: `gui/` (window), `cli/` (command line), `steps/` (installation process), `extractors/` (data conversion), `effects/` (runs the battle effect code of `ff7.exe` and records it), `decompiler/` (field and world scripts to Lua), `formats/`, `support/` and `tables/`. |
| `src/third_party/` | Code from other projects. |
| `test/` | The tests, in the same layout as `src/`. |
| `data/` | The files that come with V-Gears: Ogre configuration, `engine/` (scripts, screens, fonts, texts, shaders) and `defaults/` (initial game configuration). No data of the original game. |

The directories of the first five rows go from the lowest layer to the highest: `common`, `formats`, `engine`, `modules` and `app`. A layer never includes headers of a higher one. The engine reaches the application and the modules through its interfaces (`src/engine/*Interface.h`).

Sources are not found automatically. Each folder of `src/` and `test/` lists its files in its own `CMakeLists.txt`, so add new files there, and add a new folder with `add_subdirectory()`.

## Make packages (optional)

V-Gears can be packaged for Linux as a `.deb` package and as a `.tar.gz` archive, and for Windows as a `.zip` archive. None of them includes data from the original game: the player still needs the data installer and their own copy of the game.

This section is about the Linux packages. To make the Windows `.zip`, follow [Build on Windows](#build-on-windows-msys2), step 6: it includes the DLLs the programs need, so it has its own requirements.

### Build the packages

Use a separate Release build, so it doesn't interfere with your development build. From the project directory:

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release -j4 --target v-gears v-gears-installer
cd build-release
cpack
```

The first build takes a while. Adjust `-j` as explained in [Build using CMake](#build-using-cmake). Making the `.deb` needs `dpkg-dev`, which comes with `build-essential`.

When `cpack` finishes, `build-release/` contains:

- `v-gears_<version>_amd64.deb`, the Debian package.
- `v-gears-<version>-Linux-x86_64.tar.gz`, the archive.
- A `.sha256` checksum file for each of them. Publish them along with the packages.

The version is the one in the `project()` line of the main `CMakeLists.txt`. To make only one of the packages, use `cpack -G DEB` or `cpack -G TGZ`.

### What's in the packages

Both have the same files:

- `bin/v-gears` and `bin/v-gears-installer`, the engine and the data installer.
- `share/v-gears/`, the V-Gears data files (configuration, scripts, screens, fonts...). The engine copies them to the user's data directory (`~/.v-gears/`) the first time it runs, and the data installer adds the game data there.
- `share/doc/v-gears/`, the documentation for players (not the build and style guides) and the license.
- `share/applications/` and `share/icons/`, the desktop files and the icons.

The `.deb` installs them under `/usr`, so both programs show in the applications menu. Install it with `apt`, so it installs the dependencies too:

```bash
sudo apt install ./v-gears_<version>_amd64.deb
```

The `.tar.gz` has the same layout in a single folder. It can be extracted anywhere and run from there (`bin/v-gears`, `bin/v-gears-installer`), without root. It doesn't add anything to the applications menu.

The Ogre plugins (`RenderSystem_GL`, `Codec_STBI`) are not in the packages: the engine loads the ones of the system's Ogre.

### Which systems can use them

The packages don't include any library: they use the ones installed in the system. The dependencies of the `.deb` are taken from the libraries the programs were built with, so it can only be installed in systems that have the same versions (the same Ogre and Boost versions, especially). In practice, the packages work in the same distribution and version where they were built.

To make packages for a given distribution, build them in that distribution, for example in a container or a virtual machine. The `.tar.gz` has the same limits, but it gives no warning: if a library is missing, the programs don't start.

### Packaging options

These can be set when running `cmake` (`-D<option>=<value>`):

|Option|Default|Description|
|--|--|--|
|`CMAKE_BUILD_TYPE`|`Release`|Use `Release` for packages. With `Debug`, the programs are slower and the archive name ends in `-debug`.|
|`VGEARS_OGRE_PLUGIN_DIR`|Found at build time|Directory of the system's Ogre plugins. The engine looks for the plugins there after its data directory and its own directory. Set it if the plugins of the target system are in another place.|
|`VGEARS_PACKAGE_MAINTAINER`|The project maintainer|Name and email of the maintainer in the `.deb`.|

### Install without a package

To install V-Gears directly in the system, with the same files and layout as the packages, build it and then install it. From the project directory:

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release -j4
sudo cmake --install build-release --prefix /usr/local
```

CMake writes the list of installed files to `build-release/install_manifest.txt`. To uninstall, remove those files. This leaves their directories, and your data in `~/.v-gears/`.

```bash
sudo xargs -d '\n' rm -f -- < build-release/install_manifest.txt
```

## Build on Windows (MSYS2)

V-Gears builds on Windows with the MinGW toolchain of [MSYS2](https://www.msys2.org/). Use the **MSYS2 UCRT64** shell for everything below. You need about 10 GB of free disk space.

1. Install the tools and libraries:

```bash
pacman -S --needed git make mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja \
    mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-boost mingw-w64-ucrt-x86_64-openal mingw-w64-ucrt-x86_64-libvorbis \
    mingw-w64-ucrt-x86_64-libogg mingw-w64-ucrt-x86_64-luajit mingw-w64-ucrt-x86_64-tinyxml mingw-w64-ucrt-x86_64-ois \
    mingw-w64-ucrt-x86_64-qt5-base mingw-w64-ucrt-x86_64-zlib mingw-w64-ucrt-x86_64-libarchive \
    mingw-w64-ucrt-x86_64-freetype mingw-w64-ucrt-x86_64-zziplib mingw-w64-ucrt-x86_64-pugixml
```

2. MSYS2 only has Ogre 14 and V-Gears needs **Ogre 1.12**, so build it from source into a prefix (here `/c/dev/prefix`):

```bash
git clone --depth 1 --branch v1.12.13 https://github.com/OGRECave/ogre.git /c/dev/ogre
cmake -S /c/dev/ogre -B /c/dev/ogre-build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/c/dev/prefix \
    -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DOGRE_BUILD_SAMPLES=OFF -DOGRE_BUILD_TOOLS=OFF -DOGRE_BUILD_TESTS=OFF \
    -DOGRE_INSTALL_SAMPLES=OFF -DOGRE_INSTALL_DOCS=OFF -DOGRE_BUILD_COMPONENT_PAGING=OFF -DOGRE_BUILD_COMPONENT_TERRAIN=OFF \
    -DOGRE_BUILD_COMPONENT_VOLUME=OFF -DOGRE_BUILD_COMPONENT_PROPERTY=OFF -DOGRE_BUILD_COMPONENT_MESHLODGENERATOR=OFF \
    -DOGRE_BUILD_COMPONENT_PYTHON=OFF -DOGRE_BUILD_COMPONENT_JAVA=OFF -DOGRE_BUILD_COMPONENT_CSHARP=OFF \
    -DOGRE_BUILD_PLUGIN_PCZ=OFF -DOGRE_BUILD_PLUGIN_OCTREE=OFF -DOGRE_BUILD_PLUGIN_BSP=OFF -DOGRE_BUILD_PLUGIN_DOT_SCENE=OFF \
    -DOGRE_BUILD_PLUGIN_ASSIMP=OFF -DOGRE_BUILD_PLUGIN_EXRCODEC=OFF -DOGRE_BUILD_RENDERSYSTEM_D3D9=OFF \
    -DOGRE_BUILD_RENDERSYSTEM_D3D11=OFF -DOGRE_BUILD_RENDERSYSTEM_GL3PLUS=OFF -DOGRE_BUILD_RENDERSYSTEM_GLES2=OFF \
    -DOGRE_BITES_HAVE_SDL=OFF -DCMAKE_DISABLE_FIND_PACKAGE_SDL2=ON -DOGRE_CONFIG_THREADS=0
cmake --build /c/dev/ogre-build --target install
```

3. libx86emu has no package and only builds on Linux by default. The installer only needs its emulator core, so build it as a static library with the port I/O instructions disabled (in `mem.c`, change the `#if defined(__i386__) || defined (__x86_64__)` line before `#include <sys/io.h>` to `#if 0`):

```bash
git clone --depth 1 https://github.com/wfeldt/libx86emu.git /c/dev/libx86emu
cd /c/dev/libx86emu
sed -i 's/^#if defined(__i386__) || defined (__x86_64__)$/#if 0/' mem.c
for f in api decode mem ops ops2 prim_ops; do gcc -O2 -c -I. $f.c -o $f.o; done
mkdir -p /c/dev/prefix/lib /c/dev/prefix/include
ar rcs /c/dev/prefix/lib/libx86emu.a *.o
cp include/x86emu.h /c/dev/prefix/include/
```

4. Build V-Gears, from the project directory:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DUSE_COTIRE=OFF \
    -DCMAKE_PREFIX_PATH=/c/dev/prefix -DOGRE_ROOT=/c/dev/prefix \
    -DVGEARS_X86EMU_INCLUDE_DIR=/c/dev/prefix/include -DVGEARS_X86EMU_LIBRARY=/c/dev/prefix/lib/libx86emu.a
cmake --build build -j4
```

5. Run it. After each build, a post-build step (`CMake/WindowsDeploy.cmake`) copies next to the executables all the DLLs they need (the ones of MSYS2 and Ogre), the Ogre plugins and the Qt platform plugin. So `build/bin/` is self-contained: you can double-click `v-gears.exe` and `v-gears-installer.exe`, run them from any terminal without changing the `PATH`, or copy the whole folder to another place. To skip the copy, add `-DVGEARS_DEPLOY_DLLS=OFF` to the first `cmake` command of the previous step.

The first time it runs, the engine copies the files shipped with V-Gears to `C:\Users\<you>\v-gears`. It looks for them in the `data` folder of the source directory, which it can only find if you tell it where it is:

```bash
export VGEARS_TEMPLATE_DIR='C:\path\to\V-Gears\data'
build/bin/v-gears.exe
```

(On Windows `cmd` or PowerShell, set the variable with `set VGEARS_TEMPLATE_DIR=...` or `$env:VGEARS_TEMPLATE_DIR = '...'`.) After that first run, the variable isn't needed anymore.

The data installer also needs FFmpeg and TiMidity in the `PATH` to convert the sounds, the music and the videos (see the [data installation guide](INSTALL_DATA.md "Install Data")).

6. Make the package (optional). Build everything first, with the DLL copy on, then run `cpack` from the build directory:

```bash
cmake --build build
cd build
cpack
```

This makes `v-gears-<version>-Windows-x86_64.zip` (and a `.sha256` file). It has a top-level folder with the two executables, the DLLs, the Ogre and Qt plugins, the `data/` template, the player documentation, `THIRD_PARTY_LICENSES.md` and the texts of the licenses in `licenses/` (from `licenses/windows/` in the repository). It doesn't include any data of the original game, nor FFmpeg or TiMidity. Extract it anywhere and run `v-gears-installer.exe`.

If you distribute the package, you must also offer the source code (V-Gears is GPL v3): link the tag or the archive of the version you built. If you build with other versions of the libraries, update `THIRD_PARTY_LICENSES.md` and `licenses/windows/`.

## Build for Android (optional)

The engine can be cross-compiled for Android phones (arm64) with the NDK, and packaged into an APK (`android/build-apk.sh`, or `--release` for the signed release one). The installer is not built for Android: the data is installed on the computer and copied to the phone. The libraries have to be cross-built first (`android/build-deps.sh`). The commands, the packages needed, how the debug and release apps differ and how they are signed are in the [Android notes](ANDROID.md "Android port"); the data is copied with the [installer](INSTALL_DATA.md#copy-to-android "Copy to Android").

## Advanced build options

### Deterministic fallbacks

You don't need this for a normal build. It only matters if CMake can't find a library that is installed.

The CMake scripts include an option `USE_DETERMINISTIC_FALLBACKS` (default `ON`).
- When `ON`, CMake will attempt pragmatic fallbacks to find libraries when
	`find_package`/pkg-config do not succeed (SONAME `find_library` passes,
	appending common `/usr/lib` paths, or injecting generic `-lboost_*` flags).
- When `OFF`, CMake will not perform these fallbacks; instead require proper
	dev packages or explicit hints.

**Leave it `ON` for now, also for packages.** On Linux, the regular library detection in `src/CMakeLists.txt` is skipped because of a known bug in the script, so with the fallbacks `OFF` the build fails to link Boost and OgreBites.

If you see warnings about missing Boost or OgreBites, prefer installing the
appropriate `-dev` packages listed above, or point CMake at your OGRE/Boost
installation with `-DOGRE_ROOT=...` and `-DBoost_DIR=...`/`-DBoost_LIBRARY_DIRS`.

## Next steps

- [Install data](INSTALL_DATA.md "Install Data")
- [Android port](ANDROID.md "Android port")
- [Run V-Gears](RUN.md "Run V-Gears")
