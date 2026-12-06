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

static SDL_Renderer* g_renderer = nullptr;
static SDL_Texture* g_texture = nullptr;
static SDL_Window* g_window = nullptr;

static bool g_mouseCaptured = false;
static float g_mouseSensitivity = 0.01f;
static float g_mouseDX = 0.0f;
static float g_mouseDY = 0.0f;

static bool g_mineRequested = false;
static bool g_placeRequested = false;

constexpr float CONST_PI_F = 3.14159265f;

static void presentFramebuffer() {
	if (!g_renderer || !g_texture || !g_window)
		return;
	
	SDL_UpdateTexture(
		g_texture,
		nullptr,
		native_framebuffer,
		FRAMEBUFFER_W * (int)sizeof(uint16_t)
	);
	
	SDL_RenderClear(g_renderer);
	SDL_RenderCopy(g_renderer, g_texture, nullptr, nullptr);
	SDL_RenderPresent(g_renderer);
}

static int SDLCALL resizeEventWatcher(
	void* userdata,
	SDL_Event* event
){
	SDL_Window* window = static_cast<SDL_Window*>(userdata);
	
	if (event->type == SDL_WINDOWEVENT &&
		event->window.windowID == SDL_GetWindowID(window) &&
		event->window.event == SDL_WINDOWEVENT_EXPOSED){

		presentFramebuffer();
	}
	
	return 0;
}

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
  
  g_window = window;
  g_renderer = renderer;
  g_texture = texture;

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
  
  SDL_AddEventWatch(resizeEventWatcher, window);

  bool running = true;
  uint32_t previousMs = millis();
  
  while (running) {
	g_mineRequested = false;
	g_placeRequested = false;

    SDL_Event event;
    while (SDL_PollEvent(&event)) {
	  // Capture mouse
	  if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT && !g_mouseCaptured){
		if (SDL_SetRelativeMouseMode(SDL_TRUE) == 0) g_mouseCaptured = true;
	  }
	  // Escape key
      if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE){
		if (g_mouseCaptured){
	      SDL_SetRelativeMouseMode(SDL_FALSE);
		  g_mouseCaptured = false;
		  g_mouseDX = 0.0f;
		  g_mouseDY = 0.0f;
		}
		else{
	      running = false;
		}
	  }
	  
	  // Moving the mouse
	  if (event.type == SDL_MOUSEMOTION && g_mouseCaptured){
	    g_mouseDX += (float)event.motion.xrel;
	    g_mouseDY += (float)event.motion.yrel;
	  }
	  // Clicking the mouse
	  if (event.type == SDL_MOUSEBUTTONDOWN){
	    if (event.button.button == SDL_BUTTON_LEFT)
	  	  g_mineRequested = true;
	    if (event.button.button == SDL_BUTTON_RIGHT)
	  	  g_placeRequested = true;
	  }
		
	  // Close window
      if (event.type == SDL_QUIT) running = false;
    }
    if (!running) break;
	
	// D2.1: Desktop keyboard movement
	const uint32_t now = millis();
	float dt = (now - previousMs) * 0.001f;
	previousMs = now;
	
	// Prevent large physics jumps after a pause or debugger break
	if (dt > 0.1f ) dt = 0.1f ; // maximum 100 ms = 10 FPS
	if (dt < 0.004f) dt = 0.004f; // maximum 4 ms = 250 FPS
	
	const Uint8* keys = SDL_GetKeyboardState(nullptr);
	
	// Handle mouse capture move
	if (g_mouseCaptured){
	  player.yaw   += g_mouseDX * g_mouseSensitivity;
	  player.pitch -= g_mouseDY * g_mouseSensitivity;
	  
	  g_mouseDX = 0.0f;
	  g_mouseDY = 0.0f;
	  
	  // Keep yaw bounded to avoid unbounded growth.
	  while (player.yaw > CONST_PI_F) player.yaw -= 2*CONST_PI_F;
	  while (player.yaw < CONST_PI_F) player.yaw += 2*CONST_PI_F;
	  const float move_fwd = float(keys[SDL_SCANCODE_W])-float(keys[SDL_SCANCODE_S]);
	  const float move_strave = float(keys[SDL_SCANCODE_D])-float(keys[SDL_SCANCODE_A]);
	  const bool sprint_req = keys[SDL_SCANCODE_LSHIFT]||keys[SDL_SCANCODE_RSHIFT];
	  const bool jump_req = keys[SDL_SCANCODE_SPACE];
	}
	
	// Disable the engine's automatic demo movement.
	player.auto_demo = false;
	
	// Use the shared engine physics and collision system.
	engineStepPhysics(dt,now,move_fwd,move_strave,sprint_req,jump_req,g_mineRequested,g_placeRequested);
	
    engineRenderViewport();
    presentFramebuffer();
  }

  SDL_DelEventWatch(resizeEventWatcher, window);
  
  g_texture = nullptr;
  g_renderer = nullptr;
  g_window = nullptr;

  std::puts("[D1] SDL2 frontend closed");
  if (subchunk_pool) { std::free(subchunk_pool); subchunk_pool = nullptr; }
  SDL_DestroyTexture(texture);
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
