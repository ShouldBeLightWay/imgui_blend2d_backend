# imgui_blend2d_backend

Starter repository for a future Dear ImGui renderer backend powered by Blend2D.

## Status

- Dear ImGui, Blend2D, and SDL3 are included as git submodules.
- CMake targets are wired for:
  - `imgui` (Dear ImGui core + SDL3 platform backend)
  - `imgui_impl_blend2d` (stub backend target)
  - `example_sdl3_empty` (minimal SDL3 window example)
- **Blend2D renderer backend is not implemented yet.**
  `backends/imgui_impl_blend2d.*` currently contains only compile-safe stubs.

## Dependencies

Initialize submodules after cloning:

```bash
git submodule update --init --recursive
```

Submodules are located under `external/`:

- `external/imgui` -> `ocornut/imgui`
- `external/blend2d` -> `ShouldBeLightWay/blend2d`
- `external/SDL` -> `libsdl-org/SDL`

## Build

```bash
cmake -S . -B build
cmake --build build
```

## Run example

```bash
./build/examples/example_sdl3_empty/example_sdl3_empty
```

On Windows (Visual Studio generator), run the `example_sdl3_empty` target from the generated solution or from the corresponding build output directory.
