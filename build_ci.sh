#!/bin/bash
# GitHub Actions build: standalone LMGUI APK + in-game libmain.so.
# Expects ANDROID_HOME (SDK with platform 36, build-tools 36.0.0, NDK 28.2.13676358)
# and a signing keystore via KEYSTORE / KEYSTORE_PASS / KEY_ALIAS.
set -euo pipefail

SDK="${ANDROID_HOME:-${ANDROID_SDK_ROOT:-/usr/local/lib/android/sdk}}"
NDK="$SDK/ndk/28.2.13676358/toolchains/llvm/prebuilt/linux-x86_64/bin"
BT="$SDK/build-tools/36.0.0"
AJ="$SDK/platforms/android-36/android.jar"
export PATH="$NDK:$BT:$PATH"

CXX=aarch64-linux-android24-clang++
APP_VERSION="${APP_VERSION:-$(sed -n 's/.*android:versionName="\([^"]*\)".*/\1/p' app/src/main/AndroidManifest.xml | head -1)}"
APP_VERSION="${APP_VERSION:-dev}"
APK_NAME="LMGUI-v${APP_VERSION}.apk"
B="$RUNNER_TEMP/lmbuild"
rm -rf "$B"
mkdir -p "$B/obj" "$B/lib/arm64-v8a" "$B/classes" "$B/dex" "$B/res" dist

# ---------- standalone LMGUI APK ----------
FLAGS="-std=c++17 -O1 -fPIC -Iinclude -Ithird_party/imgui -Ithird_party/imgui/backends"
SRCS="src/lm_ui.cpp src/lm_core.cpp src/lm_overlay.cpp src/lm_jni.cpp src/esp_draw.cpp src/net_client.cpp \
third_party/imgui/imgui.cpp third_party/imgui/imgui_draw.cpp third_party/imgui/imgui_tables.cpp \
third_party/imgui/imgui_widgets.cpp third_party/imgui/backends/imgui_impl_opengl3.cpp"
for f in $SRCS; do
  $CXX $FLAGS -c "$f" -o "$B/obj/$(basename "$f" .cpp).o"
done
$CXX -shared -o "$B/lib/arm64-v8a/liblmgui.so" "$B"/obj/*.o \
  -landroid -llog -lEGL -lGLESv3 -ldl -static-libstdc++ \
  -Wl,--no-undefined -Wl,-z,max-page-size=16384

javac -source 8 -target 8 -bootclasspath "$AJ" -d "$B/classes" \
  $(find app/src/main/java java stubs -name "*.java")
d8 --min-api 24 --lib "$AJ" --output "$B/dex" $(find "$B/classes" -name "*.class")

aapt2 compile --dir app/src/main/res -o "$B/res/res.zip"
aapt2 link -o "$B/base.apk" -I "$AJ" --manifest app/src/main/AndroidManifest.xml \
  -A app/src/main/assets "$B/res/res.zip"
( cd "$B" && zip -q -j base.apk dex/classes.dex && zip -q -r base.apk lib )

if [ -n "${KEYSTORE:-}" ] && [ -f "${KEYSTORE:-}" ]; then
  apksigner sign --ks "$KEYSTORE" --ks-key-alias "${KEY_ALIAS:-lmgui}" \
    --ks-pass "pass:${KEYSTORE_PASS:-lmgui123}" --key-pass "pass:${KEYSTORE_PASS:-lmgui123}" \
    --out "dist/${APK_NAME}" "$B/base.apk"
else
  echo "::warning::no keystore supplied, shipping unsigned APK"
  cp "$B/base.apk" "dist/${APK_NAME}"
fi

# ---------- in-game libmain.so ----------
( cd ingame && CXX="$CXX" bash build.sh )
cp ingame/libmain.so dist/libmain.so
echo "APK: dist/${APK_NAME}"
ls -la dist
