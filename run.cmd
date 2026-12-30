@echo off
setlocal
cd /d "%~dp0" || exit /b 1
if not exist build mkdir build
if errorlevel 1 exit /b 1
if /i "%~1"=="test" goto test
if /i "%~1"=="baseline" goto baseline
if /i "%~1"=="benchmark" goto benchmark
if /i "%~1"=="shift" goto shift
if /i "%~1"=="cycles" goto cycles
if /i "%~1"=="all" goto all
echo Usage: run.cmd test ^| baseline ^| benchmark ^| shift ^| cycles ^| all
exit /b 1

:all
for %%S in (test baseline benchmark shift cycles) do (
    call :%%S
    if errorlevel 1 exit /b 1
)
exit /b 0

:test
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src\ground_truth.cpp -o build\ground_truth.exe || exit /b 1
build\ground_truth.exe || exit /b 1
exit /b 0

:baseline
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src\baseline.cpp -o build\baseline.exe || exit /b 1
pushd build || exit /b 1
baseline.exe
set "status=%errorlevel%"
popd
exit /b %status%

:benchmark
if not exist build\results\layer1_results.csv call :baseline
if errorlevel 1 exit /b 1
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src\benchmark.cpp -o build\benchmark.exe || exit /b 1
pushd build || exit /b 1
benchmark.exe && python ..\analysis\benchmark.py
set "status=%errorlevel%"
popd
exit /b %status%

:shift
if not exist build\shift mkdir build\shift
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src\shift.cpp -o build\shift\shift.exe || exit /b 1
pushd build\shift || exit /b 1
shift.exe > run.txt && python ..\..\analysis\shift.py
set "status=%errorlevel%"
popd
exit /b %status%

:cycles
if not exist build\cycles mkdir build\cycles
g++ -std=c++17 -O3 -Wall -Wextra -Iinclude src\experiment.cpp -o build\cycles\experiment.exe || exit /b 1
pushd build\cycles || exit /b 1
experiment.exe > run.txt && python ..\..\analysis\cycles.py
set "status=%errorlevel%"
popd
exit /b %status%
