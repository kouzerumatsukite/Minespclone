// V63gn: just enough of SDL2's API, declared only, so tests/ui/run.sh can compile-check desktop/device_sdl.cpp
// (no SDL2 in the test environment). Never linked or run.
#pragma once
#include <stdint.h>
typedef int32_t SDL_Keycode;
typedef struct SDL_Window SDL_Window; typedef struct SDL_Renderer SDL_Renderer; typedef struct SDL_Texture SDL_Texture;
typedef struct SDL_Rect { int x, y, w, h; } SDL_Rect;
typedef enum { SDL_FALSE = 0, SDL_TRUE = 1 } SDL_bool;
enum { SDL_INIT_TIMER = 1, SDL_INIT_VIDEO = 0x20, SDL_WINDOWPOS_CENTERED = 0x2FFF0000, SDL_WINDOW_RESIZABLE = 0x20,
       SDL_RENDERER_ACCELERATED = 2, SDL_RENDERER_PRESENTVSYNC = 4, SDL_PIXELFORMAT_ARGB8888 = 0x16362004,
       SDL_TEXTUREACCESS_STREAMING = 1 };
enum { SDL_QUIT = 0x100, SDL_WINDOWEVENT = 0x200, SDL_KEYDOWN = 0x300, SDL_KEYUP, SDL_MOUSEMOTION = 0x400, SDL_MOUSEBUTTONDOWN };
enum { SDL_WINDOWEVENT_FOCUS_LOST = 13 };
enum { SDL_BUTTON_LEFT = 1, SDL_BUTTON_RIGHT = 3 };
enum { SDLK_RETURN = '\r', SDLK_ESCAPE = 27, SDLK_SPACE = ' ', SDLK_0 = '0', SDLK_1 = '1', SDLK_3 = '3', SDLK_5 = '5', SDLK_a = 'a', SDLK_d = 'd',
       SDLK_e = 'e', SDLK_m = 'm', SDLK_q = 'q', SDLK_s = 's', SDLK_w = 'w', SDLK_F2 = 0x4000003B, SDLK_F12 = 0x40000045,
       SDLK_RIGHT = 0x4000004F, SDLK_LEFT, SDLK_DOWN, SDLK_UP, SDLK_KP_ENTER = 0x40000058, SDLK_LSHIFT = 0x400000E1, SDLK_RSHIFT = 0x400000E5 };
typedef struct { SDL_Keycode sym; } SDL_Keysym;
typedef struct { uint32_t type; uint8_t repeat; SDL_Keysym keysym; } SDL_KeyboardEvent;
typedef struct { uint32_t type; uint8_t button; } SDL_MouseButtonEvent;
typedef struct { uint32_t type; int32_t xrel, yrel; } SDL_MouseMotionEvent;
typedef struct { uint32_t type; uint8_t event; } SDL_WindowEvent;
typedef union { uint32_t type; SDL_KeyboardEvent key; SDL_MouseButtonEvent button; SDL_MouseMotionEvent motion; SDL_WindowEvent window; } SDL_Event;
#define SDL_HINT_RENDER_SCALE_QUALITY "SDL_RENDER_SCALE_QUALITY"
extern "C" {
int SDL_Init(uint32_t); void SDL_Quit(void); const char* SDL_GetError(void); uint32_t SDL_GetTicks(void);
SDL_Window* SDL_CreateWindow(const char*, int, int, int, int, uint32_t); void SDL_DestroyWindow(SDL_Window*);
SDL_Renderer* SDL_CreateRenderer(SDL_Window*, int, uint32_t); void SDL_DestroyRenderer(SDL_Renderer*);
SDL_bool SDL_SetHint(const char*, const char*); int SDL_RenderSetLogicalSize(SDL_Renderer*, int, int);
SDL_Texture* SDL_CreateTexture(SDL_Renderer*, uint32_t, int, int, int); void SDL_DestroyTexture(SDL_Texture*);
int SDL_UpdateTexture(SDL_Texture*, const SDL_Rect*, const void*, int); int SDL_SetRenderDrawColor(SDL_Renderer*, uint8_t, uint8_t, uint8_t, uint8_t);
int SDL_RenderClear(SDL_Renderer*); int SDL_RenderCopy(SDL_Renderer*, SDL_Texture*, const SDL_Rect*, const SDL_Rect*); void SDL_RenderPresent(SDL_Renderer*);
int SDL_PollEvent(SDL_Event*); int SDL_SetRelativeMouseMode(SDL_bool);
}
