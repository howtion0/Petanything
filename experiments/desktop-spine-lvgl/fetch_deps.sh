#!/bin/sh
# Explicit dependency download; dependencies remain local and keep their licenses.
set -eu
cd "$(dirname "$0")"
SL_VENDOR_DIR=${SL_VENDOR_DIR:-"$PWD/../../.local/dependencies/desktop-spine-lvgl"}
mkdir -p "$SL_VENDOR_DIR"
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT HUP INT TERM
fetch_tar() {
    name=$1
    url=$2
    if [ ! -d "$SL_VENDOR_DIR/$name" ]; then
        curl -fL --retry 3 "$url" -o "$scratch/source.tar.gz"
        mkdir -p "$scratch/$name"
        tar -xzf "$scratch/source.tar.gz" --strip-components=1 -C "$scratch/$name"
        mv "$scratch/$name" "$SL_VENDOR_DIR/$name"
    fi
}
fetch_tar lvgl-9.2.2 https://github.com/lvgl/lvgl/archive/refs/tags/v9.2.2.tar.gz
fetch_tar spine-runtimes-4.2 https://github.com/EsotericSoftware/spine-runtimes/archive/e7dc1435fa4a0083ab431f1b28e083c14a1f5c68.tar.gz
fetch_tar SDL-release-2.30.11 https://github.com/libsdl-org/SDL/archive/refs/tags/release-2.30.11.tar.gz
if [ ! -d "$SL_VENDOR_DIR/spine21" ]; then
    fetch_tar spine-runtimes-2.1.25 https://github.com/EsotericSoftware/spine-runtimes/archive/142e770e5b4b42395a3a0a68ff3c8a21ba2774eb.tar.gz
    mkdir -p "$SL_VENDOR_DIR/spine21"
    cp -R "$SL_VENDOR_DIR/spine-runtimes-2.1.25/spine-c/src" "$SL_VENDOR_DIR/spine21/"
    cp -R "$SL_VENDOR_DIR/spine-runtimes-2.1.25/spine-c/include" "$SL_VENDOR_DIR/spine21/"
fi
if [ ! -f "$SL_VENDOR_DIR/stb_image.h" ]; then
    curl -fL --retry 3 https://raw.githubusercontent.com/nothings/stb/f0569113c93ad095470c54bf34a17b36646bbbb5/stb_image.h -o "$SL_VENDOR_DIR/stb_image.h"
fi
if [ ! -f "$SL_VENDOR_DIR/STB-LICENSE" ]; then
    curl -fL --retry 3 https://raw.githubusercontent.com/nothings/stb/f0569113c93ad095470c54bf34a17b36646bbbb5/LICENSE -o "$SL_VENDOR_DIR/STB-LICENSE"
fi
