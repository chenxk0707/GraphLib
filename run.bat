@echo off
setlocal
chcp 65001 >nul
if not defined CXX set "CXX=g++"
if "%~1"=="--check" goto headers
if not exist "%~dp0build" mkdir "%~dp0build"
if /i "%~x1"==".cpp" goto custom
"%CXX%" -std=c++17 -O2 -Wall -Wextra -pedantic -I"%~dp0include" "%~dp0app\main.cpp" -o "%~dp0build\graph_demo.exe"
if errorlevel 1 exit /b 1
"%~dp0build\graph_demo.exe" %*
exit /b %errorlevel%

:custom
if not "%~2"=="" goto usage
if not exist "%~f1" goto usage
"%CXX%" -std=c++17 -O2 -Wall -Wextra -pedantic -I"%~dp0include" "%~f1" -o "%~dp0build\graph_program.exe"
if errorlevel 1 exit /b 1
"%~dp0build\graph_program.exe"
exit /b %errorlevel%

:headers
for %%H in ("%~dp0include\GraphLib.hpp" "%~dp0include\graphlib\*.hpp") do (
    echo #include "%%~nxH" | "%CXX%" -std=c++17 -Wall -Wextra -pedantic -I"%~dp0include" -I"%~dp0include\graphlib" -x c++ -fsyntax-only -
    if errorlevel 1 exit /b 1
    echo %%~nxH OK
)
echo GraphLib headers OK
exit /b 0

:usage
echo Usage: run.bat [all, bench, topic, --check, source.cpp] 1>&2
exit /b 2
