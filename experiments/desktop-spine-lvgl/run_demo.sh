#!/bin/sh
set -eu
cd "$(dirname "$0")"
SL_VENDOR_DIR=${SL_VENDOR_DIR:-"$PWD/../../.local/dependencies/desktop-spine-lvgl"}
SL_ASSETS_DIR=${SL_ASSETS_DIR:-"$PWD/../../.local/assets/desktop-spine-lvgl"}
export SL_VENDOR_DIR
if command -v cmake >/dev/null 2>&1; then
    build_cmake=cmake
elif [ -x .tools/cmake/data/bin/cmake ]; then
    build_cmake="$PWD/.tools/cmake/data/bin/cmake"
else
    echo 'Please install CMake 3.16 or newer.' >&2
    exit 1
fi
if [ ! -f "$SL_VENDOR_DIR/spine-runtimes-4.2/spine-cpp/spine-cpp/include/spine/spine.h" ]; then ./fetch_deps.sh; fi
"$build_cmake" -S . -B build -DSL_VENDOR_DIR="$SL_VENDOR_DIR" -DCMAKE_BUILD_TYPE=Release -DSL_USE_SDL=ON
"$build_cmake" --build build -j 4
mkdir -p output
exec ./build/spine_lvgl_demo "$SL_VENDOR_DIR/spine-runtimes-4.2/examples/spineboy/export/spineboy.atlas" "$SL_VENDOR_DIR/spine-runtimes-4.2/examples/spineboy/export/spineboy-pro.json" walk output/spineboy .55 240 430 --window
