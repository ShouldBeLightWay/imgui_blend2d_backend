#include "backends/imgui_impl_blend2d.h"

bool ImGui_ImplBlend2D_Init()
{
    ImGuiIO& io = ImGui::GetIO();
    io.BackendRendererName = "imgui_impl_blend2d_stub";
    return true;
}

void ImGui_ImplBlend2D_Shutdown()
{
    ImGuiIO& io = ImGui::GetIO();
    io.BackendRendererName = nullptr;
}

void ImGui_ImplBlend2D_NewFrame()
{
    ImGuiIO& io = ImGui::GetIO();
    unsigned char* pixels = nullptr;
    int width = 0;
    int height = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    (void)pixels;
    (void)width;
    (void)height;
}

void ImGui_ImplBlend2D_RenderDrawData(ImDrawData* draw_data)
{
    (void)draw_data;
}
