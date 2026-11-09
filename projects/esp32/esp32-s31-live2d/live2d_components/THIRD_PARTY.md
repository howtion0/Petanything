# Live2D source and asset provenance

These components were copied from the user's existing local OpenLive2DSDK at
`<original-workspace>/spine/openlive2dsdk`. They build independently of that
directory. `SOURCE_SHA256.txt` records the copied source files and asset hashes.

- `openlive2d_core/src` and `openlive2d_core/include` originate from
  `common/core/purism/src` and `common/core/purism/include`. Purism Core is
  Copyright (c) 2026 Sakura Motion Project, under the MIT license retained in
  `openlive2d_core/LICENSE`. Source copyright and SPDX notices are preserved.
- `openlive2d_renderer` comes from `common/renderers/lvgl`. This is the SDK's
  CPU RGB565 renderer. Its historical name contains LVGL, but this component
  neither includes LVGL headers nor links against LVGL.
- `atri_runtime/atri_runtime.c` adapts the model loading, action tables, touch
  mapping, IMU view/shake behavior and 2x scaling from
  `examples/esp32s3_touch_amoled_1_8_atri/main/main.c`. Board initialization,
  threads, panel submission, LVGL calls and synchronization were removed.
- `atri_runtime/assets` is an unchanged copy of that example's `main/assets`
  files: `ATRI.moc3`, `texture_00.rgb565`, `texture_00.a8`, and
  `room_window_240x320.rgb565`.

The local SDK did not contain a separate license statement for its renderer,
ATRI example or ATRI/background assets. Their inclusion for this user's board
does not assert MIT licensing of those files. Any redistribution must retain
their original ownership and comply with the applicable source/model terms.

## Integration

Add this directory to `EXTRA_COMPONENT_DIRS` before ESP-IDF's `project.cmake`,
and make the selected board's main component require `atri_runtime`. The three
component names are `openlive2d_core`, `openlive2d_renderer` and `atri_runtime`.

The caller supplies one input snapshot and an output frame buffer to
`atri_runtime_render`. A single worker owns each runtime. The output is native
RGB565, 448 x 368 landscape; panel rotation and byte order are the display
owner's responsibility. No frame allocation, queue, hardware I/O, or LVGL API
is performed during rendering.

The runtime allocates one 224 x 184 RGB565 render buffer and one same-sized
background, plus the revived model/MOC, in PSRAM only. Full-screen buffers are
owned by the display. Texture data remains embedded in flash. Dialogue mode
resets the pose and animates only `ParamMouthOpenY`; outside dialogue the
original V1 touch/actions/IMU behavior runs again. A touch already held when
leaving dialogue does not trigger a new action.

## Host validation

Run `python3 live2d_components/atri_runtime/tests/run_smoke.py` from the project
root. It builds the real runtime, Purism core, renderer and assets using host
Clang with AddressSanitizer and UndefinedBehaviorSanitizer. Only ESP heap,
logging and clock services are stubbed. The test covers visible idle/action/
IMU/mouth rendering, dialogue input isolation, carried-touch transitions,
mouth range validation, allocation-free rendering and cleanup at every PSRAM
allocation failure. Temporary binaries are removed automatically.
