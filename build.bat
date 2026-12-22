@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
where g++ >nul 2>&1
if errorlevel 1 (
    echo Please add the MinGW g++ bin directory to PATH.
    exit /b 1
)
set "flags=-std=c++11 -O2 -Wall -Wextra -pedantic -static -Iinclude"
set "core=src\train.cpp src\planner.cpp src\storage.cpp"
g++ %flags% %core% src\main.cpp -o build\lastticket.exe
if errorlevel 1 exit /b 1
g++ %flags% %core% tests\tests.cpp -o build\tests.exe
if errorlevel 1 exit /b 1
build\tests.exe
if errorlevel 1 exit /b 1
echo Ready. Run build\lastticket.exe --demo
