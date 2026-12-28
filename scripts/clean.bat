@echo off
if exist build (
    move build\tree-lights-atmega128-tests.hex .
    move build\tree-lights-atmega128.hex .
    rmdir /s /q build
    echo Build directory cleaned.
) else (
    echo Nothing to clean.
)
