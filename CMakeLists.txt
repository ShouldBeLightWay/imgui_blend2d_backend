cmake_minimum_required(VERSION 3.20)

project(imgui_blend2d_backend LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(UNIX AND NOT APPLE)
    set(SDL_UNIX_CONSOLE_BUILD ON CACHE BOOL "Allow SDL builds without X11/Wayland" FORCE)
endif()

add_subdirectory(external/SDL EXCLUDE_FROM_ALL)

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

target_link_libraries(imgui_impl_blend2d PUBLIC imgui)

add_subdirectory(examples)
