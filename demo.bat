@echo off
setlocal
cd /d "%~dp0"
if not exist build\lastticket.exe call build.bat
if not exist build\lastticket.exe (
    pause
    exit /b 1
)
build\lastticket.exe --demo
if errorlevel 1 pause
