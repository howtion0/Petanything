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
    echo 'Please install CMake 3.16 or newer.' >&2; exit 1
fi
if [ ! -f "$SL_VENDOR_DIR/spine-runtimes-4.2/examples/chibi-stickers/export/chibi-stickers.json" ]; then ./fetch_deps.sh; fi
"$build_cmake" -S . -B build -DSL_VENDOR_DIR="$SL_VENDOR_DIR" -DCMAKE_BUILD_TYPE=Release -DSL_USE_SDL=ON
"$build_cmake" --build build -j 4
mkdir -p output
asset_root="$SL_VENDOR_DIR/spine-runtimes-4.2/examples"
case "${1:-misaki}" in
    misaki)
        export SL_SKIN=misaki
        exec ./build/spine_lvgl_demo "$asset_root/chibi-stickers/export/chibi-stickers.atlas" "$asset_root/chibi-stickers/export/chibi-stickers.json" emotes/wave output/chibi-misaki .52 240 405 --window ;;
    girl)
        export SL_SKIN=full-skins/girl
        exec ./build/spine_lvgl_demo "$asset_root/mix-and-match/export/mix-and-match.atlas" "$asset_root/mix-and-match/export/mix-and-match-pro.json" dance output/mix-girl .45 250 420 --window ;;
    celestial)
        unset SL_SKIN
        mkdir -p output/celestial
        exec ./build/spine_lvgl_demo "$asset_root/celestial-circus/export/celestial-circus.atlas" "$asset_root/celestial-circus/export/celestial-circus-pro.json" swing output/celestial/window .18 250 340 --window ;;
    owl)
        unset SL_SKIN
        exec ./build/spine_lvgl_demo "$asset_root/owl/export/owl.atlas" "$asset_root/owl/export/owl-pro.json" idle output/owl .30 240 290 --window ;;
    *) echo 'Usage: ./run_cute_demo.sh [misaki|girl|owl|celestial]' >&2; exit 2 ;;
esac
