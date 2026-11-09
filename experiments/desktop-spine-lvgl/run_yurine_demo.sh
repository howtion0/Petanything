#!/bin/sh
set -eu
cd "$(dirname "$0")"
SL_VENDOR_DIR=${SL_VENDOR_DIR:-"$PWD/../../.local/dependencies/desktop-spine-lvgl"}
SL_ASSETS_DIR=${SL_ASSETS_DIR:-"$PWD/../../.local/assets/desktop-spine-lvgl"}
export SL_VENDOR_DIR
cmake_bin=".tools/cmake/data/bin/cmake"
[ -x "$cmake_bin" ] || cmake_bin=cmake
"$cmake_bin" -S . -B build -DSL_VENDOR_DIR="$SL_VENDOR_DIR" -DSL_USE_SDL=ON -DCMAKE_BUILD_TYPE=Release > /tmp/spine-yurine-configure.log 2>&1
"$cmake_bin" --build build --target spine21_lvgl_demo -j 8 > /tmp/spine-yurine-build.log 2>&1
mkdir -p output/yurine
unset SL_SKIN
exec ./build/spine21_lvgl_demo "$SL_ASSETS_DIR"/gfl-yurine/yurine.atlas "$SL_ASSETS_DIR"/gfl-yurine/yurine.skel "${1:-wait}" output/yurine/window 1.7 185 390 --window
