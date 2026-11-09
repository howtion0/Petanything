#!/bin/sh
set -eu
cd "$(dirname "$0")"
SL_VENDOR_DIR=${SL_VENDOR_DIR:-"$PWD/../../.local/dependencies/desktop-spine-lvgl"}
SL_ASSETS_DIR=${SL_ASSETS_DIR:-"$PWD/../../.local/assets/desktop-spine-lvgl"}
export SL_VENDOR_DIR
exec ./run_cute_demo.sh celestial
