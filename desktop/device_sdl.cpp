// V63gn: D2 — the whole firmware UI in an SDL2 window (splash, menus, settings, Memory view, logs, gameplay),
// beside D1 (native_sdl.cpp, the bare renderer). The device runs through desktop/device_host.h, the same code
// web/simulator.html runs, so both behave alike.
//
//   bash desktop/build-device-sdl.sh            (MSYS2 UCRT64 with SDL2, like build-sdl.sh)
//   ./desktop/minespclone_device.exe [--tft | --oled | --dual] [--data DIR]
//
// Keys (as the web controller): W A S D move / menu up-down-adjust, arrows turn / menu, Space or Enter jump /
// select, Shift sprint, E mine, Q place, M menu, 1-5 block (4 glass, 5 cactus). Click the window to capture the mouse: move looks,
// left = mine, right = place; Esc lets the mouse go. F2 switches TFT / OLED / both (a restart, like swapping the
// panel). F12 or closing the window quits. The device's serial log goes to this console.
// Data (worlds, logs, settings) lives in DIR, default ./device_data, so it survives restarts.
#include <SDL.h>          // first: the Arduino layer defines short macros (bit, INPUT, HIGH, ...)
#include "device_host.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#if defined(_WIN32)
#include <process.h>
#define MSC_EXECV _execv
#else
#include <unistd.h>
#define MSC_EXECV execv
#endif

static void logToConsole(const char* text, size_t n) { fwrite(text, 1, n, stdout); fflush(stdout); }

static uint16_t keyBit(SDL_Keycode k) {
  switch (k) {
    case SDLK_w: return 1;    case SDLK_s: return 2;    case SDLK_a: return 4;    case SDLK_d: return 8;
    case SDLK_SPACE: case SDLK_RETURN: case SDLK_KP_ENTER: return 16;
    case SDLK_LSHIFT: case SDLK_RSHIFT: return 32;
    case SDLK_LEFT: return 64; case SDLK_RIGHT: return 128; case SDLK_UP: return 256; case SDLK_DOWN: return 512;
    default: return 0;
  }
}

static const char* screenArg(devhost::Screen s) { return s == devhost::SCREEN_OLED ? "--oled" : s == devhost::SCREEN_DUAL ? "--dual" : "--tft"; }

// A restart is a fresh process, as on the board: every static in the firmware starts over.
static void restartAs(const char* exe, devhost::Screen s, const std::string& data) {
  SDL_Quit();
  fflush(stdout);
  const char* args[] = {exe, screenArg(s), "--data", data.c_str(), nullptr};
  MSC_EXECV(exe, (char* const*)args);
  std::perror("restart failed");
  std::exit(1);
}

int main(int argc, char** argv) {
  devhost::Screen screen = devhost::SCREEN_TFT;
  std::string data = "device_data";
  for (int i = 1; i < argc; ++i) {
    if (!strcmp(argv[i], "--oled")) screen = devhost::SCREEN_OLED;
    else if (!strcmp(argv[i], "--dual")) screen = devhost::SCREEN_DUAL;
    else if (!strcmp(argv[i], "--tft")) screen = devhost::SCREEN_TFT;
    else if (!strcmp(argv[i], "--data") && i + 1 < argc) data = argv[++i];
  }
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) { std::fprintf(stderr, "SDL_Init: %s\n", SDL_GetError()); return 1; }

  devhost::log_sink = logToConsole;
  devhost::boot(screen, data.c_str(), SDL_GetTicks());

  const int w = devhost::OUT_W, h = devhost::outHeight();
  const int scale = h > 128 ? 4 : 5;
  const char* title = screen == devhost::SCREEN_OLED ? "Minespclone " MINESPCLONE_VERSION " - OLED"
                    : screen == devhost::SCREEN_DUAL ? "Minespclone " MINESPCLONE_VERSION " - OLED + TFT"
                    : "Minespclone " MINESPCLONE_VERSION " - TFT";
  SDL_Window* win = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w * scale, h * scale, SDL_WINDOW_RESIZABLE);
  SDL_Renderer* ren = win ? SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC) : nullptr;
  if (!ren && win) ren = SDL_CreateRenderer(win, -1, 0);
  if (!win || !ren) { std::fprintf(stderr, "SDL window: %s\n", SDL_GetError()); return 1; }
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
  SDL_RenderSetLogicalSize(ren, w, h);
  SDL_Texture* tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, w, h);
  std::vector<uint32_t> pixels((size_t)w * (size_t)h);

  uint16_t keys = 0;
  bool captured = false, running = true;
  while (running) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_QUIT) running = false;
      else if (e.type == SDL_KEYDOWN && !e.key.repeat) {
        const SDL_Keycode k = e.key.keysym.sym;
        if (k == SDLK_F12) running = false;
        else if (k == SDLK_F2) restartAs(argv[0], (devhost::Screen)((screen + 1) % 3), data);
        else if (k == SDLK_ESCAPE) { captured = false; SDL_SetRelativeMouseMode(SDL_FALSE); }
        else if (k == SDLK_e) devhost::mine();
        else if (k == SDLK_q) devhost::place();
        else if (k == SDLK_m) devhost::menu();
        else if (k >= SDLK_1 && k <= SDLK_5) devhost::block((int)(k - SDLK_0));
        else if (uint16_t b = keyBit(k)) { keys |= b; devhost::setKeys(keys); }
      } else if (e.type == SDL_KEYUP) {
        if (uint16_t b = keyBit(e.key.keysym.sym)) { keys &= (uint16_t)~b; devhost::setKeys(keys); }
      } else if (e.type == SDL_MOUSEBUTTONDOWN) {
        if (!captured) { captured = true; SDL_SetRelativeMouseMode(SDL_TRUE); }
        else if (e.button.button == SDL_BUTTON_LEFT) devhost::mine();
        else if (e.button.button == SDL_BUTTON_RIGHT) devhost::place();
      } else if (e.type == SDL_MOUSEMOTION && captured) {
        devhost::look((int)(e.motion.xrel * 3.2f), (int)(-e.motion.yrel * 2.8f));   // as the web pointer lock
      } else if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
        keys = 0; devhost::setKeys(0);                // no stuck keys after Alt-Tab
      }
    }
    devhost::step(SDL_GetTicks());
    if (devhost::needRestart()) restartAs(argv[0], screen, data);   // Reset, settings resets, ...
    devhost::render(pixels.data());
    SDL_UpdateTexture(tex, nullptr, pixels.data(), w * (int)sizeof(uint32_t));
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    SDL_RenderCopy(ren, tex, nullptr, nullptr);
    SDL_RenderPresent(ren);
  }
  SDL_DestroyTexture(tex); SDL_DestroyRenderer(ren); SDL_DestroyWindow(win); SDL_Quit();
  return 0;
}
