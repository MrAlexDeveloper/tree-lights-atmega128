@echo off
if not exist "..\tree_sim.c" (
    echo ..\tree_sim.c not found
    exit /b 1
)

copy /y "..\tree_sim.c" .

mingw32-make clean
mingw32-make

dir tree_sim*
