@echo off
rem Double-click to build the installer. The work is done in make_installer.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0make_installer.ps1"
pause
