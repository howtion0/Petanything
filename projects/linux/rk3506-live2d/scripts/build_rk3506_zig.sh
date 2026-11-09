#!/usr/bin/env bash
set -euo pipefail

# Build the portable Core and RGB565+A8 renderer for Luckfox Lyra Zero W.
# This intentionally does not build the X11/LVGL desktop example: that target
# depends on host window-system libraries and is not the board application.

ROOT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
ZIG_BIN=${ZIG_BIN:-zig}
OUT_DIR=${OUT_DIR:-"$ROOT_DIR/build/rk3506-zig"}
TARGET=${TARGET:-arm-linux-gnueabihf}

COMMON_FLAGS=(
  -target "$TARGET"
  -mcpu=cortex_a7
  -mfpu=vfpv3-d16
  -mfloat-abi=hard
  -I"$ROOT_DIR/common/core/include"
  -I"$ROOT_DIR/common/core/purism/include"
  -I"$ROOT_DIR/common/core/purism/src"
)

CORE_OBJ_DIR="$OUT_DIR/core-obj"
RENDERER_OBJ_DIR="$OUT_DIR/renderer-obj"
mkdir -p "$CORE_OBJ_DIR" "$RENDERER_OBJ_DIR"

for source in "$ROOT_DIR"/common/core/purism/src/*.c; do
  object="$CORE_OBJ_DIR/$(basename "${source%.c}").o"
  echo "[CC] $(basename "$source")"
  "$ZIG_BIN" cc "${COMMON_FLAGS[@]}" -O2 -c "$source" -o "$object"
done

echo "[AR] libPurismCore.a"
"$ZIG_BIN" ar rcs "$OUT_DIR/libPurismCore.a" "$CORE_OBJ_DIR"/*.o

echo "[CC] lvgl_renderer.c"
"$ZIG_BIN" cc "${COMMON_FLAGS[@]}" \
  -I"$ROOT_DIR/common/renderers/lvgl/include" \
  -O3 -ffast-math \
  -c "$ROOT_DIR/common/renderers/lvgl/src/lvgl_renderer.c" \
  -o "$RENDERER_OBJ_DIR/lvgl_renderer.o"

echo "[AR] libOpenLive2DRendererLVGL.a"
"$ZIG_BIN" ar rcs "$OUT_DIR/libOpenLive2DRendererLVGL.a" \
  "$RENDERER_OBJ_DIR/lvgl_renderer.o"

echo "[CC] core_probe.c"
"$ZIG_BIN" cc "${COMMON_FLAGS[@]}" -O2 \
  -c "$ROOT_DIR/tools/core_probe/core_probe.c" \
  -o "$OUT_DIR/core_probe.o"

echo "[LD] openlive2d_core_probe"
"$ZIG_BIN" cc "${COMMON_FLAGS[@]}" -O2 \
  "$OUT_DIR/core_probe.o" "$OUT_DIR/libPurismCore.a" -lm \
  -o "$OUT_DIR/openlive2d_core_probe"

file "$OUT_DIR/openlive2d_core_probe"
echo "Output: $OUT_DIR"
