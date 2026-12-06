@echo off
cd /d "%~dp0\.."
if not exist saves mkdir saves

g++ -std=c++17 -O2 -Wall -Wextra desktop\native_smoke.cpp -o desktop\minespclone_native.exe -lm
if errorlevel 1 exit /b %errorlevel%

echo.
echo Built desktop\minespclone_native.exe
echo Run with: desktop\minespclone_native.exe
