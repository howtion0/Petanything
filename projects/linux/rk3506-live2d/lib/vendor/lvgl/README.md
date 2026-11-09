# lvgl

LVGL vendor source lives here when enabled.

Fetch the pinned vendor source with:

```bash
cd /run/media/howtion/thinkplus/live2d/openlive2dsdk
scripts/vendor/fetch_lvgl.sh v9.3.0
```

The script first checks the local ESP component cache at
`$HOME/.espressif/tools/components/lvgl/lvgl/<version>/` and then falls back to
GitHub codeload.

Expected layout:

```text
lib/vendor/lvgl/
  README.md
  lvgl/        External LVGL source tree.
```

Do not put SDK runtime adapters in the vendor tree. SDK integration code belongs
under `common/display/lvgl`, `common/renderers/lvgl`, or board/port layers.
