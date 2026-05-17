#include <SDL3/SDL.h>

#include <cstring>

#include "backends/imgui_impl_blend2d.h"
#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include <blend2d/blend2d.h>

namespace
{
bool CreateRenderTarget(SDL_Window *window, SDL_Renderer *renderer, BLImage &image, SDL_Texture *&texture)
{
    int width = 0;
    int height = 0;
    if (!SDL_GetWindowSizeInPixels(window, &width, &height) || width <= 0 || height <= 0)
        return false;

    if (image.width() == width && image.height() == height && texture != nullptr)
        return true;

    if (texture != nullptr)
    {
        SDL_DestroyTexture(texture);
        texture = nullptr;
    }

    if (image.create(width, height, BL_FORMAT_PRGB32) != BL_SUCCESS)
        return false;

    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, width, height);
    return texture != nullptr;
}

bool UploadRenderTarget(SDL_Texture *texture, const BLImage &image)
{
    BLImageData image_data;
    if (image.get_data(&image_data) != BL_SUCCESS)
        return false;

    void *pixels = nullptr;
    int pitch = 0;
    if (!SDL_LockTexture(texture, nullptr, &pixels, &pitch))
        return false;

    const int width_in_bytes = image_data.size.w * 4;
    for (int y = 0; y < image_data.size.h; ++y)
    {
        std::memcpy(static_cast<unsigned char *>(pixels) + y * pitch,
                    static_cast<const unsigned char *>(image_data.pixel_data) + y * image_data.stride, width_in_bytes);
    }

    SDL_UnlockTexture(texture);
    return true;
}
} // namespace

int main(int, char **)
{
    if (!SDL_Init(SDL_INIT_VIDEO))
        return 1;

    SDL_Window *window =
        SDL_CreateWindow("imgui_blend2d_backend", 1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (window == nullptr)
    {
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(window, nullptr);
    if (renderer == nullptr)
    {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    BLImage render_target;
    SDL_Texture *texture = nullptr;
    if (!CreateRenderTarget(window, renderer, render_target, texture))
    {
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();

    if (!ImGui_ImplSDL3_InitForOther(window) || !ImGui_ImplBlend2D_Init())
    {
        ImGui::DestroyContext();
        SDL_DestroyTexture(texture);
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    bool show_demo_window = true;
    float value = 0.35f;

    bool running = true;
    while (running)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT)
                running = false;
            if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == SDL_GetWindowID(window))
                running = false;
        }

        if (!CreateRenderTarget(window, renderer, render_target, texture))
            break;

        ImGui_ImplBlend2D_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowPos(ImVec2(24.0f, 24.0f), ImGuiCond_Once);
        ImGui::SetNextWindowSize(ImVec2(420.0f, 220.0f), ImGuiCond_Once);
        ImGui::Begin("Blend2D Backend Status");
        ImGui::Text("Backend path is now BLImage -> BLContext -> SDL_Texture.");
        ImGui::Checkbox("Show Demo Window", &show_demo_window);
        ImGui::SliderFloat("Value", &value, 0.0f, 1.0f);
        ImGui::ProgressBar(value, ImVec2(-FLT_MIN, 0.0f));
        ImGui::Button("Button A", ImVec2(120.0f, 40.0f));
        ImGui::SameLine();
        ImGui::Button("Button B", ImVec2(120.0f, 40.0f));
        ImGui::End();

        if (show_demo_window)
            ImGui::ShowDemoWindow(&show_demo_window);

        ImGui::Render();

        {
            BLContext context(render_target);
            context.set_comp_op(BL_COMP_OP_SRC_COPY);
            context.fill_all(BLRgba32(22, 26, 31, 255));
            context.set_comp_op(BL_COMP_OP_SRC_OVER);
            ImGui_ImplBlend2D_RenderDrawData(ImGui::GetDrawData(), context);
            context.flush(BL_CONTEXT_FLUSH_SYNC);
        }

        if (!UploadRenderTarget(texture, render_target))
            break;

        SDL_RenderClear(renderer);
        SDL_RenderTexture(renderer, texture, nullptr, nullptr);
        SDL_RenderPresent(renderer);
    }

    ImGui_ImplBlend2D_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
