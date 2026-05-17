#include <SDL3/SDL.h>

#include "backends/imgui_impl_blend2d.h"
#include "imgui.h"
#include "imgui_impl_sdl3.h"

int main(int, char**)
{
    if (!SDL_Init(SDL_INIT_VIDEO))
        return 1;

    SDL_Window* window = SDL_CreateWindow("imgui_blend2d_backend", 1280, 720, SDL_WINDOW_RESIZABLE);
    if (window == nullptr)
    {
        SDL_Quit();
        return 1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    if (!ImGui_ImplSDL3_InitForOther(window) || !ImGui_ImplBlend2D_Init())
    {
        ImGui::DestroyContext();
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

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

        ImGui_ImplBlend2D_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
        ImGui::Render();

        SDL_Delay(16);
    }

    ImGui_ImplBlend2D_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();

    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
