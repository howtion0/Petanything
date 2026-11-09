#!/usr/bin/env sh
set -eu

VERSION="${1:-v9.5.0}"
ROOT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)"
VENDOR_DIR="$ROOT_DIR/lib/vendor/lvgl"
TARGET_DIR="$VENDOR_DIR/lvgl"
WORK_DIR="$VENDOR_DIR/_download"
ARCHIVE="$WORK_DIR/lvgl-$VERSION.tar.gz"
URL="https://codeload.github.com/lvgl/lvgl/tar.gz/refs/tags/$VERSION"
ESP_CACHE_ZIP="$HOME/.espressif/tools/components/lvgl/lvgl/${VERSION#v}/lvgl__lvgl-${VERSION}.zip"

if [ -d "$TARGET_DIR" ]; then
    echo "LVGL already exists: $TARGET_DIR"
    exit 0
fi

mkdir -p "$WORK_DIR"

if [ -f "$ESP_CACHE_ZIP" ]; then
    echo "Using cached LVGL archive: $ESP_CACHE_ZIP"
    mkdir -p "$TARGET_DIR"
    unzip -q "$ESP_CACHE_ZIP" -d "$TARGET_DIR"
else
    echo "Downloading LVGL $VERSION"
    curl -L --fail --connect-timeout 20 --max-time 900 -o "$ARCHIVE" "$URL"
    gzip -t "$ARCHIVE"
    tar -xzf "$ARCHIVE" -C "$WORK_DIR"
    mv "$WORK_DIR/lvgl-${VERSION#v}" "$TARGET_DIR"
fi

rm -rf "$WORK_DIR"
echo "LVGL installed: $TARGET_DIR"
