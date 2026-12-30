cmake_minimum_required(VERSION 3.20)
cmake_policy(SET CMP0091 NEW)
project(PrototypeModMenu LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Enforce 32-bit target check for Prototype (2009)
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "Prototype (2009) is a 32-bit x86 game. Configure CMake with -A Win32.")
endif()

set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui")
set(MINHOOK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/minhook")

add_library(minhook STATIC
    "${MINHOOK_DIR}/src/buffer.c"
    "${MINHOOK_DIR}/src/hook.c"
    "${MINHOOK_DIR}/src/trampoline.c"
    "${MINHOOK_DIR}/src/hde/hde32.c"
)
target_include_directories(minhook PUBLIC "${MINHOOK_DIR}/include")

add_library(imgui STATIC
    "${IMGUI_DIR}/imgui.cpp"
    "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp"
    "${IMGUI_DIR}/imgui_widgets.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_win32.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_dx9.cpp"
)
target_include_directories(imgui PUBLIC
    "${IMGUI_DIR}"
    "${IMGUI_DIR}/backends"
)

add_library(xinput1_3 SHARED
    src/xinput_proxy.cpp
    src/log.cpp
    src/config.cpp
    src/fps_fix.cpp
    src/engine_hooks.cpp
    src/d3d9_hook.cpp
    src/overlay.cpp
    src/xinput1_3.def
    src/version.rc
)

set_target_properties(xinput1_3 PROPERTIES
    OUTPUT_NAME "xinput1_3"
    PREFIX ""
    SUFFIX ".dll"
)

target_include_directories(xinput1_3 PRIVATE src)

target_compile_options(xinput1_3 PRIVATE /utf-8)

target_compile_definitions(xinput1_3 PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    _CRT_SECURE_NO_WARNINGS
)

target_link_libraries(xinput1_3 PRIVATE
    minhook
    imgui
    d3d9
    setupapi
    ole32
    windowscodecs
    user32
    gdi32
    winmm
)
