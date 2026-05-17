#pragma once

#include <blend2d/blend2d.h>

#include "imgui.h"

IMGUI_IMPL_API bool ImGui_ImplBlend2D_Init();
IMGUI_IMPL_API void ImGui_ImplBlend2D_Shutdown();
IMGUI_IMPL_API void ImGui_ImplBlend2D_NewFrame();
IMGUI_IMPL_API void ImGui_ImplBlend2D_RenderDrawData(ImDrawData *draw_data, BLContext &context);
