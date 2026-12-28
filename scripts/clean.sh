#!/usr/bin/env bash
set -e

if [[ -d "build" ]]; then
    rm -rf build
    echo "Build directory cleaned."
else
    echo "Nothing to clean."
fi
