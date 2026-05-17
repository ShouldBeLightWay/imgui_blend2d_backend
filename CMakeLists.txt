cmake_minimum_required(VERSION 3.20)

project(imgui_blend2d_backend LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(IMGUI_BLEND2D_ASMJIT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/asmjit")
set(IMGUI_BLEND2D_USE_JIT OFF)
if(EXISTS "${IMGUI_BLEND2D_ASMJIT_DIR}/CMakeLists.txt")
    set(IMGUI_BLEND2D_USE_JIT ON)
endif()

set(BLEND2D_STATIC ON CACHE BOOL "Build Blend2D as a static library" FORCE)
set(BLEND2D_TEST OFF CACHE BOOL "Disable Blend2D tests" FORCE)
set(BLEND2D_DEMOS OFF CACHE BOOL "Disable Blend2D demos" FORCE)
set(BLEND2D_NO_JIT ON CACHE BOOL "Disable Blend2D JIT support" FORCE)
if(IMGUI_BLEND2D_USE_JIT)
    set(ASMJIT_DIR "${IMGUI_BLEND2D_ASMJIT_DIR}" CACHE PATH "Location of asmjit for Blend2D" FORCE)
    set(BLEND2D_NO_JIT OFF CACHE BOOL "Disable Blend2D JIT support" FORCE)
endif()

if(UNIX AND NOT APPLE)
    set(SDL_UNIX_CONSOLE_BUILD ON CACHE BOOL "Allow SDL builds without X11/Wayland" FORCE)
endif()

add_subdirectory(external/SDL EXCLUDE_FROM_ALL)
add_subdirectory(external/blend2d EXCLUDE_FROM_ALL)

add_library(imgui STATIC
    external/imgui/imgui.cpp
    external/imgui/imgui_draw.cpp
    external/imgui/imgui_tables.cpp
    external/imgui/imgui_widgets.cpp
    external/imgui/imgui_demo.cpp
    external/imgui/backends/imgui_impl_sdl3.cpp
)

target_include_directories(imgui PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui
    ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui/backends
)

target_link_libraries(imgui PUBLIC SDL3::SDL3)

add_library(imgui_impl_blend2d STATIC
    backends/imgui_impl_blend2d.cpp
)

target_include_directories(imgui_impl_blend2d PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(imgui_impl_blend2d PUBLIC
    blend2d::blend2d
    imgui
)

add_subdirectory(examples)
