@echo off
setlocal enabledelayedexpansion

set "SCRIPT_DIR=%~dp0"
for %%I in ("%SCRIPT_DIR%..\..") do set "ROOT_DIR=%%~fI"
set "NONOS_DIR=%ROOT_DIR%\platforms\nonos8266"
set "NOSDK_DIR=%ROOT_DIR%\platforms\nosdk8266"
if "%OUT_DIR%"=="" set "OUT_DIR=%NONOS_DIR%\build"
if "%MAIN_MHZ%"=="" set "MAIN_MHZ=160"
if "%MMU_4816%"=="" set "MMU_4816=0"
rem V64ap: IRAM tiers (firmware\minespclone\iram_tiers.h): 1 = IRAM_ATTR only, 2 = + tier 2 (default)
if "%IRAM_TIER%"=="" set "IRAM_TIER=2"
if "%NONOS_SDK_VER%"=="" set "NONOS_SDK_VER=NONOSDK22x_190703"
if "%LWIP_LIB%"=="" set "LWIP_LIB=lwip2-536"

if "%NONOS_SDK_DIR%"=="" (
  for /d %%D in ("%LOCALAPPDATA%\Arduino15\packages\esp8266\hardware\esp8266\*") do (
    if exist "%%D\tools\sdk\lib\%NONOS_SDK_VER%" set "NONOS_SDK_DIR=%%D\tools\sdk"
  )
)
if "%NONOS_SDK_DIR%"=="" (
  echo ERROR: Could not find ESP8266 NONOS SDK directory.
  echo Install esp8266:esp8266 in Arduino IDE/CLI or set NONOS_SDK_DIR=C:\path\to\tools\sdk
  exit /b 1
)

if "%XTENSA_BIN%"=="" (
  for /d %%T in ("%LOCALAPPDATA%\Arduino15\packages\esp8266\tools\xtensa-lx106-elf-gcc\*") do (
    if exist "%%T\bin\xtensa-lx106-elf-gcc.exe" set "XTENSA_BIN=%%T\bin"
  )
)

set "CC=%XTENSA_BIN%\xtensa-lx106-elf-gcc.exe"
set "CXX=%XTENSA_BIN%\xtensa-lx106-elf-g++.exe"
set "SIZE=%XTENSA_BIN%\xtensa-lx106-elf-size.exe"
if not exist "%CC%" (
  set "CC=xtensa-lx106-elf-gcc"
  set "CXX=xtensa-lx106-elf-g++"
  set "SIZE=xtensa-lx106-elf-size"
)

if "%MMU_4816%"=="1" (
  set "MMU_FLAGS=-DMMU_IRAM_SIZE=0xC000 -DMMU_ICACHE_SIZE=0x4000"
) else (
  set "MMU_FLAGS=-DMMU_IRAM_SIZE=0x8000 -DMMU_ICACHE_SIZE=0x8000"
)

if not exist "%OUT_DIR%" mkdir "%OUT_DIR%"

set "COMMON_FLAGS=-Os -mlongcalls -mtext-section-literals -ffunction-sections -fdata-sections -fno-builtin -DICACHE_FLASH -DLWIP_OPEN_SRC -DOPENSDK -DTCP_MSS=536 -DLWIP_FEATURES=0 -DLWIP_IPV6=0 -DMAIN_MHZ=%MAIN_MHZ% -DMINESPCLONE_NONOS=1 -DMINESPCLONE_IRAM_TIER=%IRAM_TIER% -I"%NONOS_SDK_DIR%\include" -I"%NONOS_SDK_DIR%\lwip2\include""

echo [nonos8266] SDK: %NONOS_SDK_DIR% (%NONOS_SDK_VER%, lib%LWIP_LIB%)
echo [nonos8266] Preprocessing linker scripts...
"%CC%" -CC -E -P -x c -DVTABLES_IN_FLASH %MMU_FLAGS% "%NONOS_SDK_DIR%\ld\eagle.flash.4m2m.ld" -o "%OUT_DIR%\local.eagle.flash.ld" || exit /b 1
"%CC%" -CC -E -P -DVTABLES_IN_FLASH %MMU_FLAGS% "%NONOS_SDK_DIR%\ld\eagle.app.v6.common.ld.h" -o "%OUT_DIR%\local.eagle.app.v6.common.ld" || exit /b 1
rem V64ap: IRAM tier 2 template instances go into the SDK's IRAM .text output section (see build-nonos.sh)
type nul > "%OUT_DIR%\iram_tiers_local.ld"
if %IRAM_TIER% GEQ 2 type "%ROOT_DIR%\firmware\minespclone\iram_tier2.ld" >> "%OUT_DIR%\iram_tiers_local.ld"
powershell -NoProfile -Command "$p='%OUT_DIR%\local.eagle.app.v6.common.ld'; $l=Get-Content $p; $i=[Array]::FindIndex([string[]]$l,[Predicate[string]]{param($x) $x -match '}\s*>iram1_0_seg'}); if($i -ge 0){ $o=$l[0..($i-1)]+'    INCLUDE iram_tiers_local.ld'+$l[$i..($l.Length-1)]; Set-Content -Path $p -Value $o }" || exit /b 1

echo [nonos8266] Compiling nonos_boot.c (MAIN_MHZ=%MAIN_MHZ%)...
"%CC%" %COMMON_FLAGS% -std=gnu11 -I"%NONOS_DIR%\shim" -c "%NONOS_DIR%\nonos_boot.c" -o "%OUT_DIR%\nonos_boot.c.o" || exit /b 1

echo [nonos8266] Compiling upstream LittleFS v2.9.3...
"%CC%" %COMMON_FLAGS% -DLFS_NO_DEBUG -DLFS_NO_WARN -DLFS_NO_ERROR -DLFS_NO_ASSERT -std=gnu11 -c "%NOSDK_DIR%\littlefs\lfs.c" -o "%OUT_DIR%\lfs.c.o" || exit /b 1
"%CC%" %COMMON_FLAGS% -DLFS_NO_DEBUG -DLFS_NO_WARN -DLFS_NO_ERROR -DLFS_NO_ASSERT -std=gnu11 -c "%NOSDK_DIR%\littlefs\lfs_util.c" -o "%OUT_DIR%\lfs_util.c.o" || exit /b 1

echo [nonos8266] Compiling main.cpp...
"%CXX%" %COMMON_FLAGS% -std=gnu++17 -fno-exceptions -fno-rtti -fno-threadsafe-statics -I"%NONOS_DIR%\shim" -I"%NOSDK_DIR%\shim" -I"%ROOT_DIR%\firmware\minespclone" -c "%NONOS_DIR%\main.cpp" -o "%OUT_DIR%\main.cpp.o" || exit /b 1

echo [nonos8266] Linking minespclone_nonos.elf...
"%CC%" -Os -nostdlib -mlongcalls -Wl,--no-check-sections -Wl,--gc-sections -u app_entry -Wl,-static -Wl,--defsym=ets_post=0x40000e24 -Wl,--wrap=spi_flash_read -u _printf_float -Wl,-Map="%OUT_DIR%\minespclone_nonos.map" -L"%OUT_DIR%" -L"%NONOS_SDK_DIR%\ld" -L"%NONOS_SDK_DIR%\lib" -L"%NONOS_SDK_DIR%\lib\%NONOS_SDK_VER%" -T "%OUT_DIR%\local.eagle.flash.ld" -Wl,--start-group "%OUT_DIR%\nonos_boot.c.o" "%OUT_DIR%\main.cpp.o" "%OUT_DIR%\lfs.c.o" "%OUT_DIR%\lfs_util.c.o" -lhal -lphy -lpp -lnet80211 -l%LWIP_LIB% -lwpa -lcrypto -lmain -lwps -lespnow -lsmartconfig -lairkiss -lwpa2 -lm -lc -lgcc -Wl,--end-group -o "%OUT_DIR%\minespclone_nonos.elf" || exit /b 1

echo.
echo === Minespclone nonos8266 Build Complete (MAIN_MHZ=%MAIN_MHZ%) ===
"%SIZE%" "%OUT_DIR%\minespclone_nonos.elf"
echo ELF: %OUT_DIR%\minespclone_nonos.elf
