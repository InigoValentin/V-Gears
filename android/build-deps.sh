#!/usr/bin/env bash
# Cross-builds the libraries of the engine for Android into one prefix.
#
# Usage: android/build-deps.sh [library...]
#   Without arguments it builds all of them, in order: ogg vorbis tinyxml openal luajit boost freetype ogre.
#
# Environment (defaults in brackets):
#   ANDROID_NDK   Path of the NDK [/usr/lib/android-ndk]
#   ANDROID_ABI   ABI to build for [arm64-v8a]
#   ANDROID_API   Minimum Android API level [26]
#   DEPS_DIR      Where sources, build trees and the prefix go [<repo>/build-android/deps]
#   JOBS          Parallel jobs [number of cores]
#
# The result is in $DEPS_DIR/prefix/$ANDROID_ABI, to be used as CMAKE_FIND_ROOT_PATH / CMAKE_PREFIX_PATH.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ANDROID_NDK="${ANDROID_NDK:-/usr/lib/android-ndk}"
ANDROID_ABI="${ANDROID_ABI:-arm64-v8a}"
ANDROID_API="${ANDROID_API:-26}"
DEPS_DIR="${DEPS_DIR:-$ROOT/build-android/deps}"
JOBS="${JOBS:-$(nproc)}"
PREFIX="$DEPS_DIR/prefix/$ANDROID_ABI"
SRC="$DEPS_DIR/src"
BUILD="$DEPS_DIR/build/$ANDROID_ABI"
TOOLCHAIN="$ANDROID_NDK/build/cmake/android.toolchain.cmake"

# Versions. Ogre matches the one of the desktop build.
OGG_VERSION=1.3.5
VORBIS_VERSION=1.3.7
OPENAL_VERSION=1.23.1
LUAJIT_COMMIT=b82d612fe6d4d9901e63cb9fb9d7ddd201b03180
OGRE_VERSION=1.12.10
BOOST_VERSION=1.84.0
FREETYPE_VERSION=2.13.2

mkdir -p "$SRC" "$BUILD" "$PREFIX"

# The options that every CMake library gets.
cmake_common=(
    -G Ninja
    -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN"
    -DANDROID_ABI="$ANDROID_ABI"
    -DANDROID_PLATFORM="android-$ANDROID_API"
    -DANDROID_STL=c++_shared
    -DCMAKE_BUILD_TYPE=Release
    -DCMAKE_INSTALL_PREFIX="$PREFIX"
    -DCMAKE_PREFIX_PATH="$PREFIX"
    -DCMAKE_FIND_ROOT_PATH="$PREFIX"
    -DCMAKE_POSITION_INDEPENDENT_CODE=ON
    -DBUILD_SHARED_LIBS=OFF
    -DCMAKE_POLICY_VERSION_MINIMUM=3.5
)

# fetch <name> <url> <dir-after-extract>: downloads and extracts a tarball once.
fetch() {
    local name="$1" url="$2" dir="$3"
    if [ ! -d "$SRC/$dir" ]; then
        echo "== Downloading $name"
        curl -fsSL --retry 3 -o "$SRC/$name.archive" "$url"
        case "$url" in
            *.zip*|*/download) unzip -q -o "$SRC/$name.archive" -d "$SRC" ;;
            *) tar -C "$SRC" -xf "$SRC/$name.archive" ;;
        esac
        rm -f "$SRC/$name.archive"
    fi
}

# cmake_lib <name> <source dir> [options...]: configures, builds and installs.
cmake_lib() {
    local name="$1" src="$2"; shift 2
    echo "== Building $name"
    cmake -S "$src" -B "$BUILD/$name" "${cmake_common[@]}" "$@"
    cmake --build "$BUILD/$name" -j "$JOBS"
    cmake --install "$BUILD/$name"
}

build_ogg() {
    fetch ogg "https://downloads.xiph.org/releases/ogg/libogg-$OGG_VERSION.tar.xz" "libogg-$OGG_VERSION"
    cmake_lib ogg "$SRC/libogg-$OGG_VERSION" -DINSTALL_DOCS=OFF
}

build_vorbis() {
    fetch vorbis "https://downloads.xiph.org/releases/vorbis/libvorbis-$VORBIS_VERSION.tar.xz" "libvorbis-$VORBIS_VERSION"
    cmake_lib vorbis "$SRC/libvorbis-$VORBIS_VERSION"
}

build_tinyxml() {
    # TinyXML 2.6.2 has no build system: a small CMake file is written for it.
    fetch tinyxml "https://downloads.sourceforge.net/project/tinyxml/tinyxml/2.6.2/tinyxml_2_6_2.zip" tinyxml
    cat > "$SRC/tinyxml/CMakeLists.txt" <<'CM'
cmake_minimum_required(VERSION 3.10)
project(tinyxml CXX)
add_library(tinyxml STATIC tinystr.cpp tinyxml.cpp tinyxmlerror.cpp tinyxmlparser.cpp)
target_compile_definitions(tinyxml PUBLIC TIXML_USE_STL)
set_target_properties(tinyxml PROPERTIES POSITION_INDEPENDENT_CODE ON)
install(TARGETS tinyxml ARCHIVE DESTINATION lib)
install(FILES tinystr.h tinyxml.h DESTINATION include)
CM
    cmake_lib tinyxml "$SRC/tinyxml"
}

build_openal() {
    fetch openal "https://github.com/kcat/openal-soft/archive/refs/tags/$OPENAL_VERSION.tar.gz" "openal-soft-$OPENAL_VERSION"
    cmake_lib openal "$SRC/openal-soft-$OPENAL_VERSION" \
        -DLIBTYPE=SHARED -DALSOFT_UTILS=OFF -DALSOFT_EXAMPLES=OFF -DALSOFT_TESTS=OFF -DALSOFT_INSTALL_EXAMPLES=OFF
}

build_luajit() {
    # LuaJIT has its own makefile. Only arm64 is done here: the 32 bit ABIs need a 32 bit host compiler.
    [ "$ANDROID_ABI" = "arm64-v8a" ] || { echo "LuaJIT: only arm64-v8a is supported"; exit 1; }
    local bin="$ANDROID_NDK/toolchains/llvm/prebuilt/linux-x86_64/bin"
    local clang="$bin/aarch64-linux-android$ANDROID_API-clang"
    if [ ! -d "$SRC/luajit" ]; then
        echo "== Downloading luajit"
        git clone -q https://github.com/LuaJIT/LuaJIT.git "$SRC/luajit"
        git -C "$SRC/luajit" checkout -q "$LUAJIT_COMMIT"
    fi
    echo "== Building luajit"
    make -C "$SRC/luajit" clean > /dev/null
    make -C "$SRC/luajit" -j "$JOBS" amalg BUILDMODE=static HOST_CC="gcc" CROSS="$bin/llvm-" \
        STATIC_CC="$clang -fPIC" DYNAMIC_CC="$clang -fPIC" TARGET_LD="$clang" TARGET_AR="$bin/llvm-ar rcus" \
        TARGET_STRIP="$bin/llvm-strip" TARGET_SYS=Linux
    make -C "$SRC/luajit" install PREFIX="$PREFIX" BUILDMODE=static > /dev/null
}

build_boost() {
    # The release archive has a CMake build. Only the compiled libraries that the engine uses are built, the headers of all
    # of them are installed.
    fetch boost "https://github.com/boostorg/boost/releases/download/boost-$BOOST_VERSION/boost-$BOOST_VERSION.tar.xz" "boost-$BOOST_VERSION"
    cmake_lib boost "$SRC/boost-$BOOST_VERSION" \
        -DBOOST_INCLUDE_LIBRARIES="filesystem;thread;date_time;system;program_options;graph" -DBOOST_ENABLE_MPI=OFF
}

build_freetype() {
    fetch freetype "https://download.savannah.gnu.org/releases/freetype/freetype-$FREETYPE_VERSION.tar.xz" "freetype-$FREETYPE_VERSION"
    cmake_lib freetype "$SRC/freetype-$FREETYPE_VERSION" \
        -DFT_DISABLE_ZLIB=ON -DFT_DISABLE_BZIP2=ON -DFT_DISABLE_PNG=ON -DFT_DISABLE_HARFBUZZ=ON -DFT_DISABLE_BROTLI=ON
}

build_ogre() {
    # Static build with the GLES 3 render system and the STBI image codec. Freetype is built before (build_freetype),
    # as the Overlay and Bites components are left out without it. Ogre's own downloader doesn't cross-compile it.
    fetch ogre "https://github.com/OGRECave/ogre/archive/refs/tags/v$OGRE_VERSION.tar.gz" "ogre-$OGRE_VERSION"
    # Ogre's UTF string needs char_traits that the NDK's libc++ no longer has.
    cp "$ROOT/android/char_traits_shim.h" "$SRC/ogre-$OGRE_VERSION/Components/Overlay/include/"
    grep -q char_traits_shim "$SRC/ogre-$OGRE_VERSION/Components/Overlay/include/OgreUTFString.h" || \
        sed -i 's/^#include <stdexcept>/#include <stdexcept>\n#include "char_traits_shim.h"/' \
            "$SRC/ogre-$OGRE_VERSION/Components/Overlay/include/OgreUTFString.h"
    cmake_lib ogre "$SRC/ogre-$OGRE_VERSION" \
        -DOGRE_STATIC=ON -DOGRE_BUILD_DEPENDENCIES=OFF -DOGRE_BUILD_RENDERSYSTEM_GLES2=ON \
        -DOGRE_BUILD_RENDERSYSTEM_GL=OFF -DOGRE_BUILD_RENDERSYSTEM_GL3PLUS=OFF -DOGRE_BUILD_RENDERSYSTEM_GLES=OFF \
        -DOGRE_BUILD_RENDERSYSTEM_VULKAN=OFF -DOGRE_BUILD_RENDERSYSTEM_D3D9=OFF -DOGRE_BUILD_RENDERSYSTEM_D3D11=OFF \
        -DOGRE_BUILD_RENDERSYSTEM_METAL=OFF -DOGRE_BUILD_PLUGIN_STBI=ON -DOGRE_BUILD_PLUGIN_FREEIMAGE=OFF \
        -DOGRE_BUILD_PLUGIN_ASSIMP=OFF -DOGRE_BUILD_PLUGIN_EXRCODEC=OFF -DOGRE_BUILD_PLUGIN_DOT_SCENE=OFF \
        -DOGRE_BUILD_PLUGIN_BSP=OFF -DOGRE_BUILD_PLUGIN_PCZ=OFF -DOGRE_BUILD_PLUGIN_GLSLANG=OFF \
        -DOGRE_BUILD_COMPONENT_OVERLAY=ON -DOGRE_BUILD_COMPONENT_BITES=ON -DOGRE_BUILD_COMPONENT_RTSHADERSYSTEM=ON \
        -DOGRE_BUILD_COMPONENT_PAGING=OFF -DOGRE_BUILD_COMPONENT_TERRAIN=OFF -DOGRE_BUILD_COMPONENT_VOLUME=OFF \
        -DOGRE_BUILD_COMPONENT_PYTHON=OFF -DOGRE_BUILD_COMPONENT_JAVA=OFF -DOGRE_BUILD_COMPONENT_CSHARP=OFF \
        -DOGRE_BUILD_SAMPLES=OFF -DOGRE_BUILD_TOOLS=OFF -DOGRE_BUILD_TESTS=OFF -DOGRE_INSTALL_SAMPLES=OFF \
        -DOGRE_INSTALL_DOCS=OFF -DOGRE_BUILD_ANDROID_JNI_SAMPLE=OFF
    # The engine tells the Android window when its surface is lost or created again (AndroidEGLWindow), and Ogre
    # doesn't install the headers of it.
    mkdir -p "$PREFIX/include/OGRE/RenderSystems/GLSupport"
    cp -r "$SRC/ogre-$OGRE_VERSION/RenderSystems/GLSupport/include/." "$PREFIX/include/OGRE/RenderSystems/GLSupport/"
}

all="ogg vorbis tinyxml openal luajit boost freetype ogre"
for lib in ${@:-$all}; do
    "build_$lib"
done
echo "== Done: $PREFIX"
