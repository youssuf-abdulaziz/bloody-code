@echo off
if not exist "%~dp0install.ps1" (
    echo Unpack the whole zip file first, and then start Install.cmd in the unpacked folder.
    pause
    exit /b 1
)
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1"
pause
