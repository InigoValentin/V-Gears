#!/usr/bin/env bash
# Packages the engine (build-android/engine/bin/lib/libv-gears.so) into an APK that can be installed with adb.
#
# The app is a NativeActivity without Java code, so the tools needed are aapt2, zipalign, apksigner and keytool (the
# Debian packages android-sdk-build-tools, apksigner and a JDK), plus the android.jar of a platform to link the
# manifest against. Set ANDROID_JAR if it is not in build-android/platform-30 or the SDK.
#
# Usage: android/build-apk.sh [--release]
#
# Without arguments the APK is signed with the debug key (~/.android/debug.keystore, made if it doesn't exist), for testing. It has
# the package com.inigovalentin.vgears.debug and the name "V-Gears (debug)", so it can be installed next to the release one
# (each has its own data folder, Android/data/<package>/files).
# With --release it is signed with the release key, and also copied to build-android/apk/release/v-gears-X.Y.Z-android-arm64.apk,
# with its .sha256. The release key is looked for in VGEARS_RELEASE_KEYSTORE (default ~/.android/vgears-release.keystore),
# its alias is VGEARS_KEY_ALIAS (default vgears), and the password is VGEARS_KEYSTORE_PASS (asked for if not set; the key
# must have the same password as the keystore, or give VGEARS_KEY_PASS). Keep that key: an app can only be updated by an
# APK signed with the same one.
set -euo pipefail

RELEASE=0
case "${1:-}" in
    "") ;;
    --release) RELEASE=1 ;;
    *) echo "Usage: $0 [--release]" >&2; exit 2 ;;
esac

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ABI="${ANDROID_ABI:-arm64-v8a}"
BUILD="$ROOT/build-android"
PREFIX="$BUILD/deps/prefix/$ABI"
# Debug and release builds have a folder each, so building one doesn't delete the other.
OUT="$BUILD/apk/debug"
[ "$RELEASE" = 1 ] && OUT="$BUILD/apk/release"
NDK="${ANDROID_NDK:-/usr/lib/android-ndk}"
STRIP="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip"
# The version is the one of the project, and the version code grows with it: 0.7.1 is 701.
VERSION="$(sed -n 's/^project(V-Gears VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")"
[ -n "$VERSION" ] || { echo "No version in CMakeLists.txt" >&2; exit 1; }
IFS=. read -r V_MAJOR V_MINOR V_PATCH <<< "$VERSION"
VERSION_CODE=$((V_MAJOR * 10000 + V_MINOR * 100 + ${V_PATCH:-0}))

JAR="${ANDROID_JAR:-}"
if [ -z "$JAR" ]; then
    for candidate in "$BUILD"/platform-*/android-*/android.jar /usr/lib/android-sdk/platforms/android-*/android.jar; do
        [ -f "$candidate" ] && JAR="$candidate"
    done
fi
[ -n "$JAR" ] || { echo "No android.jar found: set ANDROID_JAR" >&2; exit 1; }

ENGINE="$BUILD/engine/bin/lib/libv-gears.so"
[ -f "$ENGINE" ] || { echo "Build the engine first: $ENGINE doesn't exist" >&2; exit 1; }

rm -rf "$OUT"
mkdir -p "$OUT/lib/$ABI"
# The debug information is most of the size of the library.
"$STRIP" --strip-unneeded -o "$OUT/lib/$ABI/libv-gears.so" "$ENGINE"
cp "$PREFIX/lib/libopenal.so" "$OUT/lib/$ABI/"
# OpenAL Soft is built against the shared C++ library of the NDK.
cp "$NDK/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/lib/aarch64-linux-android/libc++_shared.so" "$OUT/lib/$ABI/"

# The manifest is the one of the release. The debug build gets another package and name, so both can be on a phone.
MANIFEST="$ROOT/android/AndroidManifest.xml"
if [ "$RELEASE" = 0 ]; then
    MANIFEST="$OUT/AndroidManifest.xml"
    sed -e 's/package="com.inigovalentin.vgears"/package="com.inigovalentin.vgears.debug"/' \
        -e 's/android:label="V-Gears"/android:label="V-Gears (debug)"/' "$ROOT/android/AndroidManifest.xml" > "$MANIFEST"
    grep -q 'com.inigovalentin.vgears.debug' "$MANIFEST" && grep -q 'V-Gears (debug)' "$MANIFEST" \
        || { echo "The debug manifest was not made" >&2; exit 1; }
fi
# The launcher icon is the logo of the application: an adaptive icon (res/mipmap-anydpi-v26), made by logo/generate.sh.
aapt2 compile --dir "$ROOT/android/res" -o "$OUT/res.zip"
aapt2 link -o "$OUT/base.apk" -I "$JAR" "$OUT/res.zip" --manifest "$MANIFEST" \
    --min-sdk-version 26 --target-sdk-version 30 --version-code "$VERSION_CODE" --version-name "$VERSION"
(cd "$OUT" && zip -q -r base.apk lib)
zipalign -f -p 4 "$OUT/base.apk" "$OUT/v-gears.apk"

if [ "$RELEASE" = 1 ]; then
    KEYSTORE="${VGEARS_RELEASE_KEYSTORE:-$HOME/.android/vgears-release.keystore}"
    [ -f "$KEYSTORE" ] || { echo "The release keystore $KEYSTORE doesn't exist (set VGEARS_RELEASE_KEYSTORE)" >&2; exit 1; }
    ALIAS="${VGEARS_KEY_ALIAS:-vgears}"
    if [ -z "${VGEARS_KEYSTORE_PASS:-}" ]; then
        read -r -s -p "Password of $KEYSTORE: " VGEARS_KEYSTORE_PASS
        echo
    fi
    export VGEARS_KEYSTORE_PASS
    export VGEARS_KEY_PASS="${VGEARS_KEY_PASS:-$VGEARS_KEYSTORE_PASS}"
    apksigner sign --ks "$KEYSTORE" --ks-pass env:VGEARS_KEYSTORE_PASS --key-pass env:VGEARS_KEY_PASS \
        --ks-key-alias "$ALIAS" "$OUT/v-gears.apk"
    apksigner verify --print-certs "$OUT/v-gears.apk" | grep -E "SHA-256|Signer #1 certificate DN"
    FINAL="$OUT/v-gears-$VERSION-android-arm64.apk"
    cp "$OUT/v-gears.apk" "$FINAL"
    (cd "$OUT" && sha256sum "$(basename "$FINAL")" > "$(basename "$FINAL").sha256")
    echo "== Done (release $VERSION, code $VERSION_CODE): $FINAL"
else
    KEYSTORE="${VGEARS_KEYSTORE:-$HOME/.android/debug.keystore}"
    if [ ! -f "$KEYSTORE" ]; then
        keytool -genkeypair -keystore "$KEYSTORE" -storepass android -keypass android -alias androiddebugkey \
            -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=Android Debug,O=Android,C=US"
    fi
    apksigner sign --ks "$KEYSTORE" --ks-pass pass:android --key-pass pass:android --ks-key-alias androiddebugkey \
        "$OUT/v-gears.apk"
    echo "== Done (debug signed): $OUT/v-gears.apk"
    echo "Install: adb install -r $OUT/v-gears.apk"
fi
