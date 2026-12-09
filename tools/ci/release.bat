@echo off

echo CLEAN...
RMDIR /S /Q ".\build\"

echo INSTALL...
cmake -S "." -B "build"

echo BUILD...
cmake --build build --config Release
if errorlevel 1 (
    echo CMake configuration failed. Skipping build.
    goto :skip_build
)

echo RUN...
.\build\desktop_win64\Release\desktop_win64.exe

:skip_build