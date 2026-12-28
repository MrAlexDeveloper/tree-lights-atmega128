#!/usr/bin/env bash
set -e

# Auto-detect project name from current directory name
PROJECT="$(basename "$PWD")"
MCU="atmega128"
F_CPU="8000000UL"
BUILD_DIR="build"

# Toolchain paths
AVR_BIN="/home/user/app/avr/avr8/bin"
CC="$AVR_BIN/avr-gcc"
CXX="$AVR_BIN/avr-g++"
OBJCOPY="$AVR_BIN/avr-objcopy"
SIZE="$AVR_BIN/avr-size"

# Parse arguments (supports debug, verbose, and firmware target in any order)
OPT_FLAGS="-Os -DNDEBUG"
BUILD_MODE="Release"
TARGET_MACRO="CHRISTMAS_TREE_LIGHTS"
OUT_NAME="$PROJECT"
VERBOSE=0

for arg in "$@"; do
    case "${arg,,}" in
        debug)
            OPT_FLAGS="-Og -g3"
            BUILD_MODE="Debug"
            ;;
        verbose)
            VERBOSE=1
            ;;
        tree_lights)
            TARGET_MACRO="CHRISTMAS_TREE_LIGHTS"
            OUT_NAME="$PROJECT"
            ;;
        test_leds)
            TARGET_MACRO="TEST_LEDS"
            OUT_NAME="${PROJECT}-tests"
            ;;
    esac
done

run_cmd() {
    if [[ $VERBOSE -eq 1 ]]; then
        echo "  $*"
    fi
    "$@"
}

# Compiler and linker flags
COMMON_FLAGS="-mmcu=$MCU -DF_CPU=$F_CPU -D$TARGET_MACRO $OPT_FLAGS -Wall -Wextra -ffunction-sections -fdata-sections -Iinclude -Isrc"
CFLAGS="$COMMON_FLAGS -std=gnu11"
CXXFLAGS="$COMMON_FLAGS -std=gnu++17 -fno-exceptions -fno-rtti"
ASFLAGS="-mmcu=$MCU -DF_CPU=$F_CPU -D$TARGET_MACRO $OPT_FLAGS -x assembler-with-cpp -Iinclude -Isrc"
LDFLAGS="-mmcu=$MCU -Wl,--gc-sections -Wl,-Map=$BUILD_DIR/$OUT_NAME.map"

mkdir -p "$BUILD_DIR"

echo "=== Building $OUT_NAME [$BUILD_MODE | $TARGET_MACRO] ==="
echo "[1/4] Compiling sources..."

OBJS=()
HAS_CPP=0

# Find and compile sources in src/ (recursive) and current directory (.)
if [[ -d "src" ]]; then
    while IFS= read -r -d '' file; do
        [[ $VERBOSE -eq 0 ]] && echo "  CC  $file"
        obj="$BUILD_DIR/$(basename "${file%.c}").c.o"
        run_cmd "$CC" $CFLAGS -c "$file" -o "$obj"
        OBJS+=("$obj")
    done < <(find src -type f -name '*.c' -print0)

    while IFS= read -r -d '' file; do
        [[ $VERBOSE -eq 0 ]] && echo "  CXX $file"
        obj="$BUILD_DIR/$(basename "${file%.cpp}").cpp.o"
        run_cmd "$CXX" $CXXFLAGS -c "$file" -o "$obj"
        OBJS+=("$obj")
        HAS_CPP=1
    done < <(find src -type f -name '*.cpp' -print0)

    while IFS= read -r -d '' file; do
        [[ $VERBOSE -eq 0 ]] && echo "  AS  $file"
        obj="$BUILD_DIR/$(basename "${file%.S}").S.o"
        run_cmd "$CC" $ASFLAGS -c "$file" -o "$obj"
        OBJS+=("$obj")
    done < <(find src -type f -name '*.S' -print0)
fi

shopt -s nullglob
for file in ./*.c; do
    [[ $VERBOSE -eq 0 ]] && echo "  CC  $file"
    obj="$BUILD_DIR/$(basename "${file%.c}").c.o"
    run_cmd "$CC" $CFLAGS -c "$file" -o "$obj"
    OBJS+=("$obj")
done
shopt -u nullglob

if [[ ${#OBJS[@]} -eq 0 ]]; then
    echo "Error: No source files found in $PWD/src or $PWD!"
    exit 1
fi

echo "[2/4] Linking..."
if [[ $HAS_CPP -eq 1 ]]; then
    run_cmd "$CXX" $LDFLAGS "${OBJS[@]}" -o "$BUILD_DIR/$OUT_NAME.elf"
else
    run_cmd "$CC" $LDFLAGS "${OBJS[@]}" -o "$BUILD_DIR/$OUT_NAME.elf"
fi

echo "[3/4] Generating HEX and EEP..."
run_cmd "$OBJCOPY" -O ihex -R .eeprom "$BUILD_DIR/$OUT_NAME.elf" "$BUILD_DIR/$OUT_NAME.hex"
run_cmd "$OBJCOPY" -O ihex -j .eeprom --set-section-flags=.eeprom="alloc,load" --change-section-lma .eeprom=0 "$BUILD_DIR/$OUT_NAME.elf" "$BUILD_DIR/$OUT_NAME.eep" 2>/dev/null

echo "[4/4] Memory usage:"
run_cmd "$SIZE" --format=berkeley "$BUILD_DIR/$OUT_NAME.elf"
