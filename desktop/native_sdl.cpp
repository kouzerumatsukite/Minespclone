// D1: SDL2 presentation frontend for the shared Minespclone engine.
// The engine and its renderer remain unchanged; platformPixels writes into
// native_framebuffer and SDL uploads that RGB565 buffer as a streaming texture.
#include "native_platform.h"
#include "../firmware/minespclone/engine.h"

#include <SDL.h>

#include <cstdio>

static constexpr int WINDOW_SCALE = 5;
static constexpr int FRAMEBUFFER_W = SCREEN_W;
static constexpr int FRAMEBUFFER_H = SCREEN_H;

int main(int, char**) {
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
    std::fprintf(stderr, "[D1] SDL_Init failed: %s\n", SDL_GetError());
    return 1;
  }

  SDL_Window* window = SDL_CreateWindow(
    "Minespclone — SDL2",
    SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
    FRAMEBUFFER_W * WINDOW_SCALE, FRAMEBUFFER_H * WINDOW_SCALE,
    SDL_WINDOW_RESIZABLE
  );
  if (!window) {
    std::fprintf(stderr, "[D1] SDL_CreateWindow failed: %s\n", SDL_GetError());
    SDL_Quit();
    return 2;
  }

  SDL_Renderer* renderer = SDL_CreateRenderer(
    window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
  );
  if (!renderer) {
    // Some systems expose no accelerated renderer; software is sufficient
    // for this tiny 128x128 presentation target.
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
  }
  if (!renderer) {
    std::fprintf(stderr, "[D1] SDL_CreateRenderer failed: %s\n", SDL_GetError());
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 3;
  }

  SDL_Texture* texture = SDL_CreateTexture(
    renderer, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING,
    FRAMEBUFFER_W, FRAMEBUFFER_H
  );
  if (!texture) {
    std::fprintf(stderr, "[D1] SDL_CreateTexture failed: %s\n", SDL_GetError());
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 4;
  }

  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
  SDL_RenderSetLogicalSize(renderer, FRAMEBUFFER_W, FRAMEBUFFER_H);

  std::filesystem::create_directories("saves");
  setDefaultConfig();
  initTexturesAndPalette();
  fs_ready = true;
  if (!initNewWorld()) {
    std::fprintf(stderr, "[D1] initNewWorld() failed\n");
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 5;
  }

  std::memset(native_framebuffer, 0, sizeof(native_framebuffer));
  std::puts("[D1] SDL2 window ready; rendering Minespclone framebuffer");

  bool running = true;
  while (running) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_QUIT) running = false;
      if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)
        running = false;
    }
    if (!running) break;

    engineRenderViewport();
    if (SDL_UpdateTexture(texture, nullptr, native_framebuffer,
                          FRAMEBUFFER_W * (int)sizeof(uint16_t)) != 0) {
      std::fprintf(stderr, "[D1] SDL_UpdateTexture failed: %s\n", SDL_GetError());
      break;
    }
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, texture, nullptr, nullptr);
    SDL_RenderPresent(renderer);
  }

  std::puts("[D1] SDL2 frontend closed");
  if (subchunk_pool) { std::free(subchunk_pool); subchunk_pool = nullptr; }
  SDL_DestroyTexture(texture);
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
