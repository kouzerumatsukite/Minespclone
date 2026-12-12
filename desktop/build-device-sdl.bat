@echo off
rem V63gn: D2, the firmware UI in an SDL2 window (desktop\device_sdl.cpp over desktop\device_host.h).
cd /d "%~dp0\.."

where pkg-config >nul 2>nul
if errorlevel 1 (
  echo pkg-config not found. Use the MSYS2 UCRT64 terminal and install mingw-w64-ucrt-x86_64-pkgconf.
  exit /b 1
)
pkg-config --exists sdl2
if errorlevel 1 (
  echo SDL2 development package not found. Install mingw-w64-ucrt-x86_64-SDL2.
  exit /b 1
)
for /f "delims=" %%i in ('pkg-config --cflags sdl2') do set SDL_CFLAGS=%%i
for /f "delims=" %%i in ('pkg-config --libs sdl2') do set SDL_LIBS=%%i

g++ -std=gnu++17 -O2 -w -mconsole %SDL_CFLAGS% -Itests\ui\mock -I. desktop\device_sdl.cpp ^
-o desktop\minespclone_device.exe %SDL_LIBS% -lm
if errorlevel 1 exit /b %errorlevel%

echo.
echo Built desktop\minespclone_device.exe
echo Run with: desktop\minespclone_device.exe [--tft ^| --oled ^| --dual]
