#!/bin/sh
set -eu
cd "$(dirname "$0")"
SL_VENDOR_DIR=${SL_VENDOR_DIR:-"$PWD/../../.local/dependencies/desktop-spine-lvgl"}
SL_ASSETS_DIR=${SL_ASSETS_DIR:-"$PWD/../../.local/assets/desktop-spine-lvgl"}
export SL_VENDOR_DIR
cmake_bin=".tools/cmake/data/bin/cmake"
[ -x "$cmake_bin" ] || cmake_bin=cmake
"$cmake_bin" -S . -B build -DSL_VENDOR_DIR="$SL_VENDOR_DIR" -DSL_USE_SDL=ON -DCMAKE_BUILD_TYPE=Release > /tmp/spine-gfl-configure.log
"$cmake_bin" --build build --target spine21_lvgl_demo -j 8 > /tmp/spine-gfl-build.log
mkdir -p output/gfl
unset SL_SKIN
exec ./build/spine21_lvgl_demo "$SL_ASSETS_DIR"/gfl-rvectoragent/rvectoragent.atlas "$SL_ASSETS_DIR"/gfl-rvectoragent/rvectoragent.skel "${1:-wait}" output/gfl/window 2 240 400 --window
