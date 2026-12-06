@echo off
cd /d "%~dp0\.."
if not exist saves mkdir saves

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

g++ -std=c++17 -O2 -Wall -Wextra -mconsole ^
%SDL_CFLAGS% desktop\native_sdl.cpp ^
-Wno-unused-parameter ^
-Wno-unused-variable ^
-Wno-unused-function ^
-Wno-misleading-indentation ^
-Wno-sign-compare ^
-o desktop\minespclone_sdl.exe %SDL_LIBS% -lm
if errorlevel 1 exit /b %errorlevel%

echo.
echo Built desktop\minespclone_sdl.exe
echo Run with: desktop\minespclone_sdl.exe
