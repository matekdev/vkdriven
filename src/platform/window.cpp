#include "platform/window.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <imgui_impl_sdl3.h>

#include "vk/check.h"

Window::Window(const char* title, int width, int height, bool borderless)
{
    chk(SDL_Init(SDL_INIT_VIDEO));
    chk(SDL_Vulkan_LoadLibrary(nullptr));

    const SDL_WindowFlags frameFlag = borderless ? SDL_WINDOW_BORDERLESS : SDL_WINDOW_RESIZABLE;
    window_.reset(SDL_CreateWindow(title, width, height, SDL_WINDOW_VULKAN | frameFlag));
    chk(window_ != nullptr);
}

Window::~Window()
{
    window_.reset();
    SDL_Vulkan_UnloadLibrary();
    SDL_Quit();
}

VkExtent2D Window::sizeInPixels() const
{
    int width = 0;
    int height = 0;
    chk(SDL_GetWindowSizeInPixels(window_.get(), &width, &height));
    return {.width = static_cast<uint32_t>(width), .height = static_cast<uint32_t>(height)};
}

WindowEvents Window::pollEvents() const
{
    WindowEvents events;
    for (SDL_Event event; SDL_PollEvent(&event);)
    {
        ImGui_ImplSDL3_ProcessEvent(&event);
        if (event.type == SDL_EVENT_QUIT)
            events.quitRequested = true;
        if (event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED)
            events.resized = true;
        if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
            events.keysPressed.push_back(event.key.key);
        if (event.type == SDL_EVENT_MOUSE_MOTION)
        {
            events.mouseDeltaX += event.motion.xrel;
            events.mouseDeltaY += event.motion.yrel;
        }
    }
    return events;
}

void Window::waitForEvent() const
{
    SDL_WaitEvent(nullptr);
}

void Window::setRelativeMouseMode(bool enabled) const
{
    chk(SDL_SetWindowRelativeMouseMode(window_.get(), enabled));
}

std::span<const char* const> Window::requiredInstanceExtensions() const
{
    uint32_t count = 0;
    const char* const* extensions = SDL_Vulkan_GetInstanceExtensions(&count);
    chk(extensions != nullptr);
    return {extensions, count};
}
