@echo off
setlocal
cd /d "%~dp0" || exit /b 1
echo [1] FIFO and LRU - 12 requests, capacity 3
if not exist build mkdir build
g++ -std=c++17 -O2 -Wall -Wextra src\ground_truth.cpp -o build\ground_truth.exe
if errorlevel 1 exit /b 1
build\ground_truth.exe
if errorlevel 1 exit /b 1
echo.
echo [2] Belady - final miss counts from the week 5 experiment
findstr /b "policy," reference\benchmark\belady.csv
findstr /r ",12,[0-9],[01],[0-9]" reference\benchmark\belady.csv
if errorlevel 1 exit /b 1
echo.
echo [3] Week 7 - saved averages across 10 seeds
findstr /b "prob, 80,0,0,500, 80,0,1000,500, 80,0,1000,1000, 80,75,1000,500," reference\cycles\summary.csv
if errorlevel 1 exit /b 1
echo.
echo [4] Paired differences in hit rate - percentage points
findstr /b "prob, 80,0,0,500, 80,0,1000,500, 80,0,1000,1000, 80,75,1000,500," reference\cycles\paired.csv
if errorlevel 1 exit /b 1
