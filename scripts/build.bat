@echo off
setlocal enabledelayedexpansion

:: Auto-detect project name from current directory name
for %%I in (.) do set PROJECT=%%~nxI
set MCU=atmega128
set F_CPU=8000000UL
set BUILD_DIR=build

:: Toolchain paths
set AVR_BIN=E:\app\avr8\bin
set CC="%AVR_BIN%\avr-gcc.exe"
set CXX="%AVR_BIN%\avr-g++.exe"
set OBJCOPY="%AVR_BIN%\avr-objcopy.exe"
set SIZE="%AVR_BIN%\avr-size.exe"

:: Parse arguments (supports debug, verbose, and firmware target in any order)
set OPT_FLAGS=-Os -DNDEBUG
set BUILD_MODE=Release
set TARGET_MACRO=CHRISTMAS_TREE_LIGHTS
set OUT_NAME=%PROJECT%
set VERBOSE=0

for %%A in (%*) do (
    if /i "%%~A"=="debug" (
        set OPT_FLAGS=-Og -g3
        set BUILD_MODE=Debug
    )
    if /i "%%~A"=="verbose" (
        set VERBOSE=1
    )
    if /i "%%~A"=="tree_lights" (
        set TARGET_MACRO=CHRISTMAS_TREE_LIGHTS
        set OUT_NAME=%PROJECT%
    )
    if /i "%%~A"=="test_leds" (
        set TARGET_MACRO=TEST_LEDS
        set OUT_NAME=%PROJECT%-tests
    )
)

:: Compiler and linker flags
set COMMON_FLAGS=-mmcu=%MCU% -DF_CPU=%F_CPU% -D%TARGET_MACRO% %OPT_FLAGS% -Wall -Wextra -ffunction-sections -fdata-sections -Iinclude -Isrc
set CFLAGS=%COMMON_FLAGS% -std=gnu11
set CXXFLAGS=%COMMON_FLAGS% -std=gnu++17 -fno-exceptions -fno-rtti
set ASFLAGS=-mmcu=%MCU% -DF_CPU=%F_CPU% -D%TARGET_MACRO% %OPT_FLAGS% -x assembler-with-cpp -Iinclude -Isrc
set LDFLAGS=-mmcu=%MCU% -Wl,--gc-sections -Wl,-Map=%BUILD_DIR%\%OUT_NAME%.map

if not exist %BUILD_DIR% mkdir %BUILD_DIR%

echo === Building %OUT_NAME% [%BUILD_MODE% ^| %TARGET_MACRO%] ===
echo [1/4] Compiling sources...

set OBJS=
set HAS_CPP=0

:: Find and compile sources in src/ (including nested subdirs) and current dir (.)
if exist "src\" (
    for /r "src" %%F in (*.c) do (
        if "%VERBOSE%"=="1" (echo   %CC% %CFLAGS% -c "%%F" -o "%BUILD_DIR%\%%~nF.c.o") else (echo   CC  %%~nxF)
        %CC% %CFLAGS% -c "%%F" -o "%BUILD_DIR%\%%~nF.c.o"
        if !errorlevel! neq 0 exit /b !errorlevel!
        set OBJS=!OBJS! "%BUILD_DIR%\%%~nF.c.o"
    )
    for /r "src" %%F in (*.cpp) do (
        if "%VERBOSE%"=="1" (echo   %CXX% %CXXFLAGS% -c "%%F" -o "%BUILD_DIR%\%%~nF.cpp.o") else (echo   CXX %%~nxF)
        %CXX% %CXXFLAGS% -c "%%F" -o "%BUILD_DIR%\%%~nF.cpp.o"
        if !errorlevel! neq 0 exit /b !errorlevel!
        set OBJS=!OBJS! "%BUILD_DIR%\%%~nF.cpp.o"
        set HAS_CPP=1
    )
    for /r "src" %%F in (*.S) do (
        if "%VERBOSE%"=="1" (echo   %CC% %ASFLAGS% -c "%%F" -o "%BUILD_DIR%\%%~nF.S.o") else (echo   AS  %%~nxF)
        %CC% %ASFLAGS% -c "%%F" -o "%BUILD_DIR%\%%~nF.S.o"
        if !errorlevel! neq 0 exit /b !errorlevel!
        set OBJS=!OBJS! "%BUILD_DIR%\%%~nF.S.o"
    )
)

for %%F in (*.c) do (
    if exist "%%F" (
        if "%VERBOSE%"=="1" (echo   %CC% %CFLAGS% -c "%%F" -o "%BUILD_DIR%\%%~nF.c.o") else (echo   CC  %%F)
        %CC% %CFLAGS% -c "%%F" -o "%BUILD_DIR%\%%~nF.c.o"
        if !errorlevel! neq 0 exit /b !errorlevel!
        set OBJS=!OBJS! "%BUILD_DIR%\%%~nF.c.o"
    )
)

if "%OBJS%"=="" (
    echo Error: No source files found in %CD%\src or %CD%!
    exit /b 1
)

echo [2/4] Linking...
if "%HAS_CPP%"=="1" (
    if "%VERBOSE%"=="1" echo   %CXX% %LDFLAGS% %OBJS% -o "%BUILD_DIR%\%OUT_NAME%.elf"
    %CXX% %LDFLAGS% %OBJS% -o "%BUILD_DIR%\%OUT_NAME%.elf"
) else (
    if "%VERBOSE%"=="1" echo   %CC% %LDFLAGS% %OBJS% -o "%BUILD_DIR%\%OUT_NAME%.elf"
    %CC% %LDFLAGS% %OBJS% -o "%BUILD_DIR%\%OUT_NAME%.elf"
)
if %errorlevel% neq 0 exit /b %errorlevel%

echo [3/4] Generating HEX and EEP...
if "%VERBOSE%"=="1" (
    echo   %OBJCOPY% -O ihex -R .eeprom "%BUILD_DIR%\%OUT_NAME%.elf" "%BUILD_DIR%\%OUT_NAME%.hex"
    echo   %OBJCOPY% -O ihex -j .eeprom --set-section-flags=.eeprom="alloc,load" --change-section-lma .eeprom=0 "%BUILD_DIR%\%OUT_NAME%.elf" "%BUILD_DIR%\%OUT_NAME%.eep"
)
%OBJCOPY% -O ihex -R .eeprom "%BUILD_DIR%\%OUT_NAME%.elf" "%BUILD_DIR%\%OUT_NAME%.hex"
%OBJCOPY% -O ihex -j .eeprom --set-section-flags=.eeprom="alloc,load" --change-section-lma .eeprom=0 "%BUILD_DIR%\%OUT_NAME%.elf" "%BUILD_DIR%\%OUT_NAME%.eep" 2>nul
if %errorlevel% neq 0 exit /b %errorlevel%

echo [4/4] Memory usage:
if "%VERBOSE%"=="1" echo   %SIZE% --format=berkeley "%BUILD_DIR%\%OUT_NAME%.elf"
%SIZE% --format=berkeley "%BUILD_DIR%\%OUT_NAME%.elf"
