#!/usr/bin/env bash
# Packages the engine (build-android/engine/bin/lib/libv-gears.so) into an APK that can be installed with adb.
#
# The app is a NativeActivity without Java code, so the tools needed are aapt2, zipalign, apksigner and keytool (the
# Debian packages android-sdk-build-tools, apksigner and a JDK), plus the android.jar of a platform to link the
# manifest against. Set ANDROID_JAR if it is not in build-android/platform-30 or the SDK.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ABI="${ANDROID_ABI:-arm64-v8a}"
BUILD="$ROOT/build-android"
PREFIX="$BUILD/deps/prefix/$ABI"
OUT="$BUILD/apk"
NDK="${ANDROID_NDK:-/usr/lib/android-ndk}"
STRIP="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip"
KEYSTORE="${VGEARS_KEYSTORE:-$HOME/.android/debug.keystore}"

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

aapt2 link -o "$OUT/base.apk" -I "$JAR" --manifest "$ROOT/android/AndroidManifest.xml" \
    --min-sdk-version 26 --target-sdk-version 30 --version-code 1 --version-name 0.7.0
(cd "$OUT" && zip -q -r base.apk lib)
zipalign -f -p 4 "$OUT/base.apk" "$OUT/v-gears.apk"

if [ ! -f "$KEYSTORE" ]; then
    keytool -genkeypair -keystore "$KEYSTORE" -storepass android -keypass android -alias androiddebugkey \
        -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=Android Debug,O=Android,C=US"
fi
apksigner sign --ks "$KEYSTORE" --ks-pass pass:android --key-pass pass:android --ks-key-alias androiddebugkey \
    "$OUT/v-gears.apk"
echo "== Done: $OUT/v-gears.apk"
echo "Install: adb install -r $OUT/v-gears.apk"
