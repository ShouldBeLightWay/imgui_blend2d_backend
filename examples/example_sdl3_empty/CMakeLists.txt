add_executable(example_sdl3_empty
    main.cpp
)

target_link_libraries(example_sdl3_empty PRIVATE
    imgui
    imgui_impl_blend2d
    SDL3::SDL3
)
