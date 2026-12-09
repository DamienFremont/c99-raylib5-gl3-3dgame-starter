@echo off

echo BUILD...
cmake --build build
if errorlevel 1 (
    echo CMake configuration failed. Skipping build.
    goto :skip_build
)

echo RUN...
.\build\desktop_win64\Debug\desktop_win64.exe
@REM .\build\steamdeck_win64\Debug\steamdeck_win64.exe

:skip_build