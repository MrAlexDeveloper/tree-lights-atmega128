#!/usr/bin/env bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
"$SCRIPT_DIR/build.sh" "$@"

PROJECT="$(basename "$PWD")"
OUT_NAME="$PROJECT"
for arg in "$@"; do
    [[ "${arg,,}" == "test_leds" ]] && OUT_NAME="${PROJECT}-tests"
done

BUILD_DIR="build"
AVRDUDE="/home/user/app/avr/avrdude-v1.8/bin/avrdude"

echo "Programming EEPROM ($OUT_NAME.eep) via usbasp..."
"$AVRDUDE" -c usbasp -p m128 -U eeprom:w:"$BUILD_DIR/$OUT_NAME.eep":i
