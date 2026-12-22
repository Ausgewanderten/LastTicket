@echo off
setlocal
cd /d "%~dp0"
if not exist build\lastticket.exe call build.bat
if not exist build\lastticket.exe (
    pause
    exit /b 1
)
set "mode=--demo"
if /i "%~1"=="fresh" set "mode=--demo-fresh"
if /i "%~1"=="resume" set "mode=--demo-resume"
build\lastticket.exe %mode%
if errorlevel 1 pause
