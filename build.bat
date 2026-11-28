@echo off
REM Build on Windows with the compiler that comes with the raylib installer.
REM If raylib is installed somewhere else, change RAYLIB below.
set RAYLIB=C:\raylib\raylib
set PATH=C:\raylib\w64devkit\bin;%PATH%
g++ -std=c++11 -O2 src\*.cpp -Isrc -I%RAYLIB%\src -L%RAYLIB%\src -lraylib -lopengl32 -lgdi32 -lwinmm -o MarsRover.exe
if errorlevel 1 (echo BUILD FAILED) else (echo Built MarsRover.exe - run it!)
pause
