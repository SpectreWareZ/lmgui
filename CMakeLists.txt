cmake_minimum_required(VERSION 3.22)
project(lmgui CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ImGui sources (fetch or submodule into ./third_party/imgui)
set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui)
add_library(imgui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
    ${IMGUI_DIR}/backends/imgui_impl_android.cpp
)
target_include_directories(imgui PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/backends)

add_library(lmgui SHARED
    src/lm_core.cpp
    src/lm_ui.cpp
    src/lm_overlay.cpp
    src/lm_jni.cpp
)
target_include_directories(lmgui PUBLIC include)
target_compile_options(lmgui PRIVATE -Wall -Wextra -Wno-unused-parameter -O2 -fvisibility=hidden)
target_link_libraries(lmgui PRIVATE imgui android log EGL GLESv3)

# Do not strip JNI exports
target_link_options(lmgui PRIVATE "-Wl,--no-undefined")
