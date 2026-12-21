@echo off
setlocal
cd /d "%~dp0.."
where py >nul 2>nul && (py -3 tools\builder_server.py %* & goto :eof)
where python >nul 2>nul && (python tools\builder_server.py %* & goto :eof)
echo Python 3 is required. Install Python 3 from https://www.python.org/
pause
