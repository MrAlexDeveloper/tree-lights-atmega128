@echo off
setlocal enabledelayedexpansion

for %%I in (.) do set PROJECT=%%~nxI
set BUILD_DIR=build
set PKG_DIR=%BUILD_DIR%\release_pkg

:: Read version from VERSION file
set VERSION=
if exist "VERSION" (
    set /p VERSION=<VERSION
    set VERSION=!VERSION: =!
)

:: Parse arguments (supports "publish" and optional version override in any order)
set DO_PUBLISH=0
for %%A in (%*) do (
    if /i "%%~A"=="publish" (
        set DO_PUBLISH=1
    ) else (
        set VERSION=%%~A
    )
)

if "%VERSION%"=="" (
    echo Error: VERSION file is missing or empty, and no version argument provided!
    exit /b 1
)

:: Ensure tag starts with 'v' (e.g., 1.0.0 -> v1.0.0)
if /i not "%VERSION:~0,1%"=="v" set VERSION=v%VERSION%

set ZIP_NAME=%PROJECT%-%VERSION%-firmware.zip

echo === [1/4] Building Release Firmware Targets (%VERSION%) ===
call "%~dp0build.bat" tree_lights
if %errorlevel% neq 0 exit /b %errorlevel%

call "%~dp0build.bat" test_leds
if %errorlevel% neq 0 exit /b %errorlevel%

echo === [2/4] Staging Release Files ===
if exist "%PKG_DIR%" rmdir /s /q "%PKG_DIR%"
mkdir "%PKG_DIR%"

copy /y "%BUILD_DIR%\%PROJECT%.hex" "%PKG_DIR%\" >nul
copy /y "%BUILD_DIR%\%PROJECT%-tests.hex" "%PKG_DIR%\" >nul
if exist "README.md" copy /y "README.md" "%PKG_DIR%\" >nul
if exist "README-ru.md" copy /y "README-ru.md" "%PKG_DIR%\" >nul
if exist "LICENSE" copy /y "LICENSE" "%PKG_DIR%\" >nul
if exist "VERSION" copy /y "VERSION" "%PKG_DIR%\" >nul

echo === [3/4] Creating Archive: %BUILD_DIR%\%ZIP_NAME% ===
if exist "%BUILD_DIR%\%ZIP_NAME%" del /f /q "%BUILD_DIR%\%ZIP_NAME%"

powershell -NoProfile -Command "Compress-Archive -Path '%PKG_DIR%\*' -DestinationPath '%BUILD_DIR%\%ZIP_NAME%' -Force"
if %errorlevel% neq 0 exit /b %errorlevel%

rmdir /s /q "%PKG_DIR%"
echo Archive ready: %BUILD_DIR%\%ZIP_NAME%

:: Stop here unless "publish" flag was passed
if "%DO_PUBLISH%"=="0" exit /b 0

echo === [4/4] Creating Git Tag and GitHub Release (%VERSION%) ===
git tag -a "%VERSION%" -m "Release %VERSION%"
if %errorlevel% neq 0 exit /b %errorlevel%

git push origin "%VERSION%"
if %errorlevel% neq 0 exit /b %errorlevel%

where gh >nul 2>&1
if %errorlevel% equ 0 (
    echo Publishing release via GitHub CLI...
    gh release create "%VERSION%" "%BUILD_DIR%\%ZIP_NAME%" "%BUILD_DIR%\%PROJECT%.hex" "%BUILD_DIR%\%PROJECT%-tests.hex" --title "Release %VERSION%" --notes "ATmega128 51-LED Xmas Tree firmware (%VERSION%)"
) else (
    echo Tag %VERSION% pushed! GitHub CLI (gh) not found - upload %BUILD_DIR%\%ZIP_NAME% manually on GitHub Releases page.
)
