#!/usr/bin/env bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT="$(basename "$PWD")"
BUILD_DIR="build"
PKG_DIR="$BUILD_DIR/release_pkg"

# Read version from VERSION file (strip whitespace/CR)
VERSION=""
if [[ -f "VERSION" ]]; then
    VERSION="$(tr -d ' \t\r\n' < VERSION)"
fi

# Parse arguments (supports "publish" and optional version override in any order)
DO_PUBLISH=0
for arg in "$@"; do
    if [[ "${arg,,}" == "publish" ]]; then
        DO_PUBLISH=1
    else
        VERSION="$arg"
    fi
done

if [[ -z "$VERSION" ]]; then
    echo "Error: VERSION file is missing or empty, and no version argument provided!"
    exit 1
fi

# Ensure tag starts with 'v' (e.g., 1.0.0 -> v1.0.0)
[[ "${VERSION,,}" != v* ]] && VERSION="v${VERSION}"

ZIP_NAME="${PROJECT}-${VERSION}-firmware.zip"

echo "=== [1/4] Building Release Firmware Targets ($VERSION) ==="
"$SCRIPT_DIR/build.sh" tree_lights
"$SCRIPT_DIR/build.sh" test_leds

echo "=== [2/4] Staging Release Files ==="
rm -rf "$PKG_DIR"
mkdir -p "$PKG_DIR"

cp "$BUILD_DIR/${PROJECT}.hex" "$PKG_DIR/"
cp "$BUILD_DIR/${PROJECT}-tests.hex" "$PKG_DIR/"
[[ -f "README.md" ]] && cp "README.md" "$PKG_DIR/"
[[ -f "README-ru.md" ]] && cp "README-ru.md" "$PKG_DIR/"
[[ -f "LICENSE" ]] && cp "LICENSE" "$PKG_DIR/"
[[ -f "VERSION" ]] && cp "VERSION" "$PKG_DIR/"

echo "=== [3/4] Creating Archive: $BUILD_DIR/$ZIP_NAME ==="
rm -f "$BUILD_DIR/$ZIP_NAME"
(cd "$PKG_DIR" && zip -q -r "../$ZIP_NAME" .)

rm -rf "$PKG_DIR"
echo "Archive ready: $BUILD_DIR/$ZIP_NAME"

# Stop here unless "publish" flag was passed
if [[ $DO_PUBLISH -eq 0 ]]; then
    exit 0
fi

echo "=== [4/4] Creating Git Tag and GitHub Release ($VERSION) ==="
git tag -a "$VERSION" -m "Release $VERSION"
git push origin "$VERSION"

if command -v gh >/dev/null 2>&1; then
    echo "Publishing release via GitHub CLI..."
    gh release create "$VERSION" \
        "$BUILD_DIR/$ZIP_NAME" \
        "$BUILD_DIR/${PROJECT}.hex" \
        "$BUILD_DIR/${PROJECT}-tests.hex" \
        --title "Release $VERSION" \
        --notes "ATmega128 51-LED Xmas Tree firmware ($VERSION)"
else
    echo "Tag $VERSION pushed! GitHub CLI (gh) not found - upload $BUILD_DIR/$ZIP_NAME manually on GitHub Releases page."
fi
