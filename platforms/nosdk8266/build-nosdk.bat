@echo off
setlocal enabledelayedexpansion

rem Bare-metal ESP8266 (nosdk8266) build & flash script for Windows.
rem Auto-detects xtensa-lx106-elf-gcc on PATH or inside Arduino15's ESP8266 package.
rem
rem Usage:
rem   nosdk8266\build-nosdk.bat                (build ELF + .bin at 160 MHz)
rem   nosdk8266\build-nosdk.bat COM3           (build + flash to COM3)
rem   set MAIN_MHZ=231 && nosdk8266\build-nosdk.bat COM3

set "ROOT_DIR=%~dp0..\.."
set "NOSDK_DIR=%~dp0"
if "%NOSDK_DIR:~-1%"=="\" set "NOSDK_DIR=%NOSDK_DIR:~0,-1%"
if "%OUT_DIR%"=="" set "OUT_DIR=%NOSDK_DIR%\build"
if "%MAIN_MHZ%"=="" set "MAIN_MHZ=160"
rem V64ap: IRAM tiers (firmware\minespclone\iram_tiers.h): 1 = IRAM_ATTR only, 2, 3 = all (default)
if "%IRAM_TIER%"=="" set "IRAM_TIER=3"
if "%FLASH_MODE%"=="" set "FLASH_MODE=dio"
if not "%~1"=="" set "COM_PORT=%~1"

rem ---- Locate xtensa-lx106-elf toolchain ------------------------------------
set "TOOL_BIN="
where xtensa-lx106-elf-gcc.exe >nul 2>nul
if %errorlevel%==0 (
  for /f "delims=" %%I in ('where xtensa-lx106-elf-gcc.exe') do (
    if "!TOOL_BIN!"=="" set "TOOL_BIN=%%~dpI"
  )
)

if "%TOOL_BIN%"=="" (
  set "ARDUINO_TOOLS=%LOCALAPPDATA%\Arduino15\packages\esp8266\tools\xtensa-lx106-elf-gcc"
  if exist "!ARDUINO_TOOLS!" (
    for /f "delims=" %%D in ('dir /b /ad /o-n "!ARDUINO_TOOLS!"') do (
      if "!TOOL_BIN!"=="" if exist "!ARDUINO_TOOLS!\%%D\bin\xtensa-lx106-elf-gcc.exe" (
        set "TOOL_BIN=!ARDUINO_TOOLS!\%%D\bin\"
      )
    )
  )
)

if "%TOOL_BIN%"=="" (
  echo [nosdk8266] ERROR: xtensa-lx106-elf-gcc.exe not found on PATH or in Arduino15.
  echo Install the ESP8266 board package in Arduino IDE, or build via WSL2 with ./platforms/nosdk8266/build-nosdk.sh.
  exit /b 1
)

if "%TOOL_BIN:~-1%"=="\" set "TOOL_BIN=%TOOL_BIN:~0,-1%"
for %%I in ("%TOOL_BIN%\..") do set "TOOL_ROOT=%%~fI"

set "CC=%TOOL_BIN%\xtensa-lx106-elf-gcc.exe"
set "CXX=%TOOL_BIN%\xtensa-lx106-elf-g++.exe"
set "SIZE=%TOOL_BIN%\xtensa-lx106-elf-size.exe"
set "SYS_INC=%TOOL_ROOT%\xtensa-lx106-elf\include"
set "SYS_LIB=%TOOL_ROOT%\xtensa-lx106-elf\lib"

for /f "delims=" %%L in ('"%CC%" -print-libgcc-file-name') do set "LIBGCC=%%L"

echo [nosdk8266] Toolchain: %TOOL_BIN%
echo [nosdk8266] MAIN_MHZ=%MAIN_MHZ%  OUT_DIR=%OUT_DIR%

if not exist "%OUT_DIR%" mkdir "%OUT_DIR%"

set "COMMON_FLAGS=-Os -mlongcalls -mtext-section-literals -ffunction-sections -fdata-sections -fno-builtin -DMAIN_MHZ=%MAIN_MHZ% -DMINESPCLONE_NOSDK=1 -DMINESPCLONE_IRAM_TIER=%IRAM_TIER%"
if exist "%SYS_INC%" set "COMMON_FLAGS=%COMMON_FLAGS% -isystem "%SYS_INC%""

echo [nosdk8266] Compiling nosdk_boot.c...
"%CC%" %COMMON_FLAGS% -std=gnu11 -c "%NOSDK_DIR%\nosdk_boot.c" -o "%OUT_DIR%\nosdk_boot.o"
if errorlevel 1 exit /b 1

echo [nosdk8266] Compiling upstream LittleFS v2.9.3 (lfs.c, lfs_util.c)...
set "LFS_FLAGS=-DLFS_NO_DEBUG -DLFS_NO_WARN -DLFS_NO_ERROR -DLFS_NO_ASSERT"
"%CC%" %COMMON_FLAGS% %LFS_FLAGS% -std=gnu11 -c "%NOSDK_DIR%\littlefs\lfs.c" -o "%OUT_DIR%\lfs.o"
if errorlevel 1 exit /b 1
"%CC%" %COMMON_FLAGS% %LFS_FLAGS% -std=gnu11 -c "%NOSDK_DIR%\littlefs\lfs_util.c" -o "%OUT_DIR%\lfs_util.o"
if errorlevel 1 exit /b 1

echo [nosdk8266] Assembling rom_trampolines.S...
"%CC%" -c "%NOSDK_DIR%\rom_trampolines.S" -o "%OUT_DIR%\rom_trampolines.o"
if errorlevel 1 exit /b 1

echo [nosdk8266] Compiling main.cpp...
"%CXX%" %COMMON_FLAGS% -std=gnu++17 -fno-exceptions -fno-rtti -fno-threadsafe-statics ^
  -I"%NOSDK_DIR%\shim" -I"%ROOT_DIR%\firmware\minespclone" ^
  -c "%NOSDK_DIR%\main.cpp" -o "%OUT_DIR%\main.o"
if errorlevel 1 exit /b 1

rem V64ap: template instances for the IRAM tiers up to IRAM_TIER (minespclone_nosdk.ld INCLUDEs this file in .text)
type nul > "%OUT_DIR%\iram_tiers_local.ld"
if %IRAM_TIER% GEQ 2 type "%ROOT_DIR%\firmware\minespclone\iram_tier2.ld" >> "%OUT_DIR%\iram_tiers_local.ld"
if %IRAM_TIER% GEQ 3 type "%ROOT_DIR%\firmware\minespclone\iram_tier3.ld" >> "%OUT_DIR%\iram_tiers_local.ld"

echo [nosdk8266] Linking minespclone_nosdk.elf (IRAM tier %IRAM_TIER%)...
"%CC%" -nostdlib -mlongcalls -Wl,--gc-sections ^
  -Wl,-Map="%OUT_DIR%\minespclone_nosdk.map" -L"%OUT_DIR%" ^
  -T "%NOSDK_DIR%\ld\rom_addresses.ld" ^
  -T "%NOSDK_DIR%\ld\minespclone_nosdk.ld" ^
  "%OUT_DIR%\nosdk_boot.o" "%OUT_DIR%\rom_trampolines.o" "%OUT_DIR%\main.o" "%OUT_DIR%\lfs.o" "%OUT_DIR%\lfs_util.o" ^
  -L"%SYS_LIB%" -Wl,--start-group -lc -lm "%LIBGCC%" -Wl,--end-group ^
  -o "%OUT_DIR%\minespclone_nosdk.elf"
if errorlevel 1 exit /b 1

echo.
echo === Minespclone nosdk8266 Section Sizes (MAIN_MHZ=%MAIN_MHZ%) ===
"%SIZE%" "%OUT_DIR%\minespclone_nosdk.elf"

rem ---- Convert ELF to flashable .bin images via esptool ---------------------
set "ESPTOOL_CMD="
python -m esptool version >nul 2>nul
if %errorlevel%==0 set "ESPTOOL_CMD=python -m esptool"

if "%ESPTOOL_CMD%"=="" (
  set "ARDUINO_HW=%LOCALAPPDATA%\Arduino15\packages\esp8266\hardware\esp8266"
  if exist "!ARDUINO_HW!" (
    for /f "delims=" %%V in ('dir /b /ad /o-n "!ARDUINO_HW!"') do (
      if "!ESPTOOL_CMD!"=="" if exist "!ARDUINO_HW!\%%V\tools\esptool\esptool.py" (
        set "ESPTOOL_CMD=python "!ARDUINO_HW!\%%V\tools\esptool\esptool.py""
      )
    )
  )
)

if "%ESPTOOL_CMD%"=="" (
  echo.
  echo [nosdk8266] ELF ready: %OUT_DIR%\minespclone_nosdk.elf
  echo Install esptool ^(pip install esptool^) to generate .bin images and flash.
  exit /b 0
)

echo.
echo [nosdk8266] Generating flash images (%FLASH_MODE%, 4MB)...
%ESPTOOL_CMD% --chip esp8266 elf2image --flash_mode %FLASH_MODE% --flash_size 4MB ^
  -o "%OUT_DIR%\minespclone_nosdk-" "%OUT_DIR%\minespclone_nosdk.elf"
if errorlevel 1 exit /b 1

if "%COM_PORT%"=="" (
  echo.
  echo Ready to flash! Run:
  echo   %ESPTOOL_CMD% --chip esp8266 --port COM3 --baud 460800 write_flash --flash_mode %FLASH_MODE% --flash_size 4MB 0x00000 "%OUT_DIR%\minespclone_nosdk-0x00000.bin" 0x10000 "%OUT_DIR%\minespclone_nosdk-0x10000.bin"
  echo Or re-run: nosdk8266\build-nosdk.bat COM3
  exit /b 0
)

echo.
echo [nosdk8266] Flashing to %COM_PORT%...
%ESPTOOL_CMD% --chip esp8266 --port %COM_PORT% --baud 460800 write_flash ^
  --flash_mode %FLASH_MODE% --flash_size 4MB ^
  0x00000 "%OUT_DIR%\minespclone_nosdk-0x00000.bin" ^
  0x10000 "%OUT_DIR%\minespclone_nosdk-0x10000.bin"
if errorlevel 1 exit /b 1

echo [nosdk8266] Done! Open Serial Monitor at 115200 baud on %COM_PORT%.
