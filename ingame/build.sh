#!/bin/bash
set -e
CXX=${CXX:-aarch64-linux-android24-clang++}
FLAGS="-std=c++17 -O1 -fPIC -Iinclude -Isrc -I../third_party/imgui -I../third_party/imgui/backends"
SRC="main.cpp src/diag.cpp src/guard.cpp src/il2cpp_api.cpp src/entity.cpp src/esp.cpp src/aim.cpp src/net.cpp src/lm_core.cpp src/lm_ui.cpp src/lm_overlay.cpp src/lm_jni.cpp src/esp_draw.cpp src/net_client.cpp ../third_party/imgui/imgui.cpp ../third_party/imgui/imgui_draw.cpp ../third_party/imgui/imgui_tables.cpp ../third_party/imgui/imgui_widgets.cpp ../third_party/imgui/backends/imgui_impl_opengl3.cpp"
rm -rf obj && mkdir -p obj
for f in $SRC; do
  o=obj/$(basename "$f" .cpp).o
  $CXX $FLAGS -c "$f" -o "$o"
done
$CXX -shared -o libmain.so obj/*.o -landroid -llog -lEGL -lGLESv3 -ldl -static-libstdc++ -Wl,--no-undefined -Wl,-z,max-page-size=16384
echo built
