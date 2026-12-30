@echo off
setlocal
cd /d "%~dp0" || exit /b 1
if not exist build mkdir build
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src\quick_demo.cpp -o build\quick_demo.exe || exit /b 1
build\quick_demo.exe %*
exit /b %errorlevel%
