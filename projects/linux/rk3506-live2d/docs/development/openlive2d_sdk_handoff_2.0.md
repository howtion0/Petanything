# OpenLive2D SDK 2.0 Handoff

This document records the custom-action authoring work after the 1.4 ESP32-S3
Touch LCD 2 hardware baseline.

## Release

```text
version: 2.0
date: 2026-06-20
base hardware version: v1.4
important compatibility note: v1.4 does not contain the WebUI
board: Waveshare ESP32-S3-Touch-LCD-2
example: examples/esp32s3_touch_lcd_2_atri
tool: tools/action_editor
```

## What Changed

```text
1. Added a standalone action editor:
   - tools/action_editor/index.html
   - tools/action_editor/common/app.js
   - tools/action_editor/common/styles.css

2. Split action-editor data by ownership:
   - tools/action_editor/common/ contains shared UI logic and styling
   - tools/action_editor/models/atri/ contains ATRI parameter config
   - tools/action_editor/models/atri/examples/ contains ATRI example actions
   - tools/action_editor/scripts/ contains host helper scripts

3. Added native action preview:
   - tools/action_editor/scripts/render_action_preview.py
   - uses examples/linux_lvgl_x11 with --action-file
   - auto-detects Linux and builds linux-x86_64-lvgl_x11 if needed

4. Added ESP32-S3 ATRI think action:
   - touch random action set includes think
   - first tap after reset forces think
   - every fourth tap forces think
   - think is longer and more visually distinct than the initial import

5. Kept v1.4 as the hardware baseline:
   - v1.4 tag points to 88e0998
   - WebUI starts after v1.4
   - 2.0 is the custom-action authoring line
```

## Current Version Boundaries

```text
v1.4:
  ESP32-S3 hardware baseline
  core0 peripheral/LCD submit split
  core1 LVGL/action/render path
  no WebUI

v2.0:
  action editor WebUI
  native Linux action preview workflow
  ESP32 think action integration
  known WebUI/native preview mismatch documented
```

## Action Editor Files

```text
tools/action_editor/
  index.html
    Browser entry point. Opens directly from disk.

  common/
    app.js
      Shared editor behavior, slider state, keyframe recording, JSON export,
      approximate browser preview, action import, and presets.
    styles.css
      Shared editor styles.

  models/atri/
    params.js
      ATRI parameter list generated from ATRI.moc3 plus ATRI.cdi3.json names.
    examples/
      raise_combo.openlive2d_action.json
      think.openlive2d_action.json

  scripts/
    generate_model_params.py
      Regenerates params.js from the real model.
    render_action_preview.py
      Runs an exported action through the native Linux LVGL/X11 renderer.
```

## Action JSON Format

```json
{
  "format": "openlive2d.action.v1",
  "name": "think",
  "duration_ms": 2400,
  "distill_resolution": 512,
  "interpolation": "smoothstep",
  "tracks": [
    {
      "id": "ParamAngleY",
      "keys": [[0, 0], [480, -20], [1320, -12], [1872, -16], [2400, 0]]
    }
  ]
}
```

Rules:

```text
tracks[].id:
  Must be the real moc3 parameter id.

tracks[].keys:
  [time_ms, value] pairs.

interpolation:
  The editor and native preview both use smoothstep for current action clips.

.moc3:
  Do not write generated actions into .moc3. Keep actions external.
```

## Current Critical Issue

The WebUI generated tracks and the native render result can appear different.

Root cause:

```text
Browser WebUI preview:
  - is an HTML/CSS approximation
  - does not load the real moc3
  - maps selected ids to hand-authored CSS transforms
  - uses approximate formulas for Param12, Param13, and some hand rotation ids

Native Linux preview:
  - loads the real distilled ATRI model
  - applies every exported track id directly to the real model parameter
  - calls csmUpdateModel()
  - renders through the LVGL path used by the SDK
```

Effect:

```text
The WebUI can be useful for rough timing, but it is not precise enough for final
motion authoring. A hand or face value that looks right in the browser may be
weaker, reversed, or visually different in the real renderer.
```

Current rule:

```text
Trust render_action_preview.py, not the browser puppet, before importing an
action into ESP32.
```

## Validation Commands

Open the editor:

```sh
xdg-open tools/action_editor/index.html
```

Preview an exported action with the real renderer:

```sh
tools/action_editor/scripts/render_action_preview.py \
  tools/action_editor/models/atri/examples/think.openlive2d_action.json \
  --seconds 2 --no-build
```

Known accepted preview evidence for the current think action:

```text
custom_action_name think
custom_action_duration_ms 2400
custom_action_tracks 8
custom_action_keys 33
live2d_model_updates 38
```

Build and flash ESP32-S3:

```sh
source scripts/esp-idf/export.sh
idf.py -C examples/esp32s3_touch_lcd_2_atri build
idf.py -C examples/esp32s3_touch_lcd_2_atri -p /dev/ttyACM0 flash
```

Monitor for touch action logs:

```sh
idf.py -C examples/esp32s3_touch_lcd_2_atri -p /dev/ttyACM0 monitor
```

Expected verification behavior:

```text
first tap after reset:
  tap action think

every fourth tap:
  tap action think

other taps:
  random action from the full tap action set

shake:
  shake action wave
```

## ESP32 Action Integration State

The ESP32 firmware does not load action JSON at runtime yet. It uses built-in C
action tables in:

```text
examples/esp32s3_touch_lcd_2_atri/main/main.c
```

The current integrated tap action enum contains:

```text
talk
nod
wave
shy
raise_left_hand
raise_right_hand
raise_both_hands
think
```

The current `think` implementation drives:

```text
Param12
Param13
ParamBodyAngleZ
ParamAngleY
ParamEyeLOpen
ParamEyeROpen
ParamMouthForm
ParamCheek
```

Current touch/render tuning:

```text
ATRI_RENDER_PERIOD_MS=120
ATRI_TAP_ACTION_DURATION_US=1600000
ATRI_THINK_ACTION_DURATION_US=2400000
```

The render period was lowered from the 1.4 hardware baseline `300ms` to `120ms`
so quick taps are easier to capture while verifying actions. This costs more
CPU. The better next step is to split action/touch polling cadence from render
cadence, then restore render scheduling based on measured renderer throughput.

## Data Flow

```text
Browser action editor
  |
  | exports *.openlive2d_action.json
  v
Native Linux preview helper
  |
  | passes --action-file
  v
Linux LVGL/X11 renderer
  |
  | load_custom_action_file()
  | live2d_apply_custom_action()
  | csmUpdateModel()
  v
Real model preview
```

Current ESP32 path:

```text
Chosen action values
  |
  | manually copied into C key arrays
  v
examples/esp32s3_touch_lcd_2_atri/main/main.c
  |
  | touch starts built-in action
  | action tables write Live2D parameters
  v
csmUpdateModel()
  |
  v
RGB565+A8 software render -> LCD
```

Target ESP32 path:

```text
*.openlive2d_action.json
  |
  v
build-time action packer
  |
  v
compact const C tables
  |
  v
shared action player on ESP32
```

## Recommended Next Work

```text
1. Fix preview parity:
   Preferred path: make the editor use the native renderer for preview frames,
   screenshots, or a local preview bridge. Do not continue relying on the CSS
   puppet for exact arm/face authoring.

2. Add an action packer:
   Convert openlive2d.action.v1 JSON into compact C tables and generate an
   action registry for ESP32.

3. Replace per-action C functions:
   Keep one generic action player that applies generated tracks by parameter
   index and smoothstep interpolation.

4. Decouple input/action cadence from render cadence:
   Poll touch and update action state quickly, but render at the measured
   sustainable frame period.

5. Improve parameter discovery UI:
   Add search, grouping, favorites, and a way to mark known-good parameters for
   ATRI hands, face, mouth, and body.

6. Add visual regression checks:
   Save native preview frames for known actions so changes to mapping or
   renderer behavior are visible during handoff.
```

## Known Risks

```text
1. The browser preview can mislead action authors until preview parity is fixed.
2. ESP32 action import is manual, so JSON and C tables can drift.
3. The 120ms render period improves touch verification but increases CPU load.
4. Some ATRI parameter names from CDI are unclear or mojibake; parameter ids are
   more reliable than display names.
5. The LVGL renderer is still CPU-bound on ESP32-S3; action tooling does not
   solve the software raster bottleneck.
```
