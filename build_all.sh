#!/bin/bash
# Build LMGUI standalone APK + ingame libmain.so inside proot Ubuntu NDK.
set -e
export PATH=/root/android-sdk/ndk/28.2.13676358/toolchains/llvm/prebuilt/linux-x86_64/bin:$PATH
CXX=aarch64-linux-android24-clang++
AJ=/root/android-sdk/platforms/android-36/android.jar
AAPT2=/data/data/ai.antigem/files/usr/bin/aapt2
D8=/data/data/ai.antigem/files/usr/bin/d8
BT=/root/android-sdk/build-tools/36.0.0
SRC=/data/data/ai.antigem/files/home/lmgui
B=/tmp/lmapk

APP_VERSION=$(sed -n 's/.*android:versionName="\([^"]*\)".*/\1/p' app/src/main/AndroidManifest.xml | head -1)
APP_VERSION=${APP_VERSION:-dev}
rm -rf $B && mkdir -p $B/obj $B/lib/arm64-v8a $B/classes $B/dex
cd $SRC
FLAGS="-std=c++17 -O1 -fPIC -Iinclude -Ithird_party/imgui -Ithird_party/imgui/backends"
for f in src/lm_ui.cpp src/lm_core.cpp src/lm_overlay.cpp src/lm_jni.cpp src/esp_draw.cpp src/net_client.cpp third_party/imgui/imgui.cpp third_party/imgui/imgui_draw.cpp third_party/imgui/imgui_tables.cpp third_party/imgui/imgui_widgets.cpp third_party/imgui/backends/imgui_impl_opengl3.cpp; do
    $CXX $FLAGS -c "$f" -o "$B/obj/$(basename "$f" .cpp).o"
done
$CXX -shared -o $B/lib/arm64-v8a/liblmgui.so $B/obj/*.o \
    -landroid -llog -lEGL -lGLESv3 -ldl -static-libstdc++ -Wl,--no-undefined -Wl,-z,max-page-size=16384
echo "lib ok"

javac -source 8 -target 8 -bootclasspath $AJ -d $B/classes $(find app/src/main/java java stubs -name "*.java")
$D8 --min-api 24 --lib $AJ --output $B/dex $(find $B/classes -name "*.class")
$AAPT2 compile --dir app/src/main/res -o $B/res.zip
$AAPT2 link -o $B/base.apk -I $AJ --manifest app/src/main/AndroidManifest.xml \
    -A app/src/main/assets $B/res.zip
cd $B
zip -q -j base.apk dex/classes.dex
zip -q -r base.apk lib
$BT/apksigner sign --ks /storage/emulated/0/LMGUI/key.jks --ks-key-alias lmgui \
    --ks-pass pass:lmgui123 --key-pass pass:lmgui123 --out final.apk base.apk
cp final.apk "/storage/emulated/0/Download/LMGUI-v${APP_VERSION}.apk"
echo "apk shipped"

cd /storage/emulated/0/LMGUI/ingame
bash build.sh
echo "ingame built"
ls -la libmain.so
