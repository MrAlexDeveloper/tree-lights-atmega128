@echo off
if exist build (
    echo rmdir /s /q build
    rmdir /s /q build
    echo Build directory cleaned.
) else (
    echo Nothing to clean.
)
