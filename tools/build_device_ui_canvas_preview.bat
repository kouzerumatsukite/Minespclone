@echo off
set ROOT=%~dp0.. 
g++ -std=c++17 -O2 -I"%ROOT%" "%ROOT%\tools\device_ui_canvas_preview.cpp" -o "%ROOT%\tools\device_ui_canvas_preview.exe"
if errorlevel 1 exit /b %errorlevel%
