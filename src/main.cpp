#include "vulkan_engine.h"
#include "neural_renderer.h"
#include <cstdio>
#include <chrono>

int main(int, char**) {
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Vulkan Neural Render",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1280, 720,
        SDL_WINDOW_VULKAN | SDL_WINDOW_SHOWN
    );
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        return 1;
    }

    VulkanEngine engine;
    NeuralRenderer renderer;

    try {
        engine.init(window);
        renderer.init(engine);
    } catch (const std::exception& e) {
        fprintf(stderr, "Init failed: %s\n", e.what());
        return 1;
    }

    auto startTime = std::chrono::high_resolution_clock::now();
    bool running = true;

    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT)
                running = false;
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)
                running = false;
        }

        auto now = std::chrono::high_resolution_clock::now();
        float time = std::chrono::duration<float>(now - startTime).count();

        VkCommandBuffer cmd;
        uint32_t imageIndex;
        if (engine.beginFrame(cmd, imageIndex)) {
            renderer.render(engine, cmd, imageIndex, time);
            engine.endFrame(imageIndex);
        }
    }

    renderer.cleanup(engine);
    engine.cleanup();
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
