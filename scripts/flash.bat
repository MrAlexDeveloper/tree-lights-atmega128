@echo off
setlocal

:: Run build.bat in the current project directory
call "%~dp0build.bat" %*
if %errorlevel% neq 0 exit /b %errorlevel%

for %%I in (.) do set PROJECT=%%~nxI
set OUT_NAME=%PROJECT%
for %%A in (%*) do (
    if /i "%%~A"=="test_leds" set OUT_NAME=%PROJECT%-tests
)

set BUILD_DIR=build
set AVRDUDE="E:\app\avrdude-v8.1\avrdude.exe"

echo Programming Flash (%OUT_NAME%.hex) via usbasp...
%AVRDUDE% -c usbasp -p m128 -U flash:w:"%BUILD_DIR%\%OUT_NAME%.hex":i
