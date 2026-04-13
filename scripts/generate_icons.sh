#!/usr/bin/env bash
# Generate all required icon sizes from assets/icon.svg
# Requires: librsvg (brew install librsvg)
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SVG="$REPO_ROOT/assets/icon.svg"

if ! command -v rsvg-convert &>/dev/null; then
    echo "rsvg-convert not found. Install with: brew install librsvg"
    exit 1
fi

echo "Generating icons from $SVG..."

# macOS (JUCE ICON_BIG / ICON_SMALL)
rsvg-convert -w 512 -h 512 "$SVG" -o "$REPO_ROOT/assets/icons/mac/icon_512.png"
rsvg-convert -w 256 -h 256 "$SVG" -o "$REPO_ROOT/assets/icons/mac/icon_256.png"

# iOS (flutter_launcher_icons source)
rsvg-convert -w 1024 -h 1024 "$SVG" -o "$REPO_ROOT/assets/icon_1024.png"

# Android adaptive foreground (transparent background, icon centered with padding)
rsvg-convert -w 1024 -h 1024 "$SVG" -o "$REPO_ROOT/assets/icon_foreground.png"

# Android mipmap densities: "density:size" pairs
ANDROID_SIZES="mdpi:48 hdpi:72 xhdpi:96 xxhdpi:144 xxxhdpi:192"

for pair in $ANDROID_SIZES; do
    density="${pair%%:*}"
    SIZE="${pair##*:}"
    DST="$REPO_ROOT/app/android/app/src/main/res/mipmap-${density}/ic_launcher.png"
    mkdir -p "$(dirname "$DST")"
    rsvg-convert -w "$SIZE" -h "$SIZE" "$SVG" -o "$DST"
    echo "  $density: ${SIZE}x${SIZE} -> $DST"
done

echo "Done. All icons generated."
