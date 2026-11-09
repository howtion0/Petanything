# OpenLive2D Action Editor

`tools/action_editor` is a standalone browser tool for composing OpenLive2D parameter-keyframe actions. It is dependency-free and can be opened directly from disk.

```sh
xdg-open tools/action_editor/index.html
```

## Layout

```text
tools/action_editor/
  index.html                  browser entry
  common/                     shared editor UI and styles
  models/atri/                ATRI parameter config and example actions
  scripts/                    host-side helper scripts
```

The editor loads `models/atri/params.js` today. That file is generated from the real ATRI `.moc3` parameter ranges plus `ATRI.cdi3.json` names, so all model parameters are available in the slider panel. Exported action files still include only tracks that have keyframes.

## Preview Authority

The left browser preview is not the authoritative model renderer. It is a small
HTML/CSS puppet that maps a few common parameter ids to approximate head, face,
body, and arm transforms. It is useful for rough timing and rough value edits,
but it cannot prove what the real `.moc3` will do.

The native Linux preview is authoritative for action validation because it loads
the real distilled model, applies every exported action track by id, and then
calls `csmUpdateModel()`.

Current known mismatch:

```text
Browser WebUI:
  Param12/Param13 and selected hand rotation ids are converted to CSS arm transforms.
  Some parameters may look useful in the WebUI even when the real model reacts differently.

Native renderer:
  exported track id -> real moc3 parameter -> csmUpdateModel() -> LVGL renderer
  this is the result that should be trusted before importing an action to ESP32.
```

For now, always run the native preview after saving an action.

## Native Linux Preview

Use the native LVGL/X11 renderer to preview an exported action with the actual Live2D model:

```sh
tools/action_editor/scripts/render_action_preview.py \
  tools/action_editor/models/atri/examples/raise_combo.openlive2d_action.json
```

The script auto-detects Linux, finds `build/linux-x86_64/lvgl_x11/examples/linux_lvgl_x11/OpenLive2DLinuxLVGLX11`, and builds the `linux-x86_64-lvgl_x11` preset if needed. The renderer accepts the editor output directly:

```sh
./build/linux-x86_64/lvgl_x11/examples/linux_lvgl_x11/OpenLive2DLinuxLVGLX11 \
  --model ATRI_lvgl_1024 \
  --action-file tools/action_editor/models/atri/examples/raise_combo.openlive2d_action.json \
  --seconds 6
```

Regenerate ATRI parameters after changing the model:

```sh
tools/action_editor/scripts/generate_model_params.py
```

## What It Does

- Left-side live preview for face, body, mouth, and hand parameters.
- Large flat sliders for every parameter found in the selected model.
- Action naming, duration control, timeline scrubbing, playback, and keyframe recording.
- Presets for combined actions such as hand raise, outward arm open, body tilt, and nod.
- `cdi3.json` import for parameter display names.
- Action JSON export.
- Model-pack export with selected distillation resolution.

## Important File Boundary

Do not write actions into `.moc3`.

`.moc3` is the compiled model. Runtime actions should stay external:

```text
ATRI.moc3              compiled model
ATRI.cdi3.json         parameter display names
*.openlive2d_action.json  OpenLive2D action clips
*.openlive2d_model_pack.json staging bundle for model/action tooling
```

## Action Format

```json
{
  "format": "openlive2d.action.v1",
  "name": "raise_combo",
  "duration_ms": 1600,
  "distill_resolution": 512,
  "interpolation": "smoothstep",
  "tracks": [
    {
      "id": "Param12",
      "keys": [[0, 0], [400, 15], [1280, 15], [1600, 0]]
    }
  ]
}
```

`keys` are `[time_ms, value]` pairs. The editor uses smoothstep interpolation for preview. The embedded runtime can convert the same data into compact C tables during build.

## ESP32 Import Status

The current ESP32 firmware still uses built-in C action tables. Exported action
JSON does not automatically run on ESP32 yet.

To move a generated action into the ESP32 demo today:

1. Validate it with the native preview script.
2. Copy the action tracks into C key arrays in
   `examples/esp32s3_touch_lcd_2_atri/main/main.c`.
3. Add the action enum, name, random selection count, and playback case.
4. Build and flash the ESP32-S3 example.

The next tooling step should be an action packer that converts
`*.openlive2d_action.json` into compact C tables so this manual copy step is no
longer needed.

## Suggested Runtime Pipeline

```text
Action Editor JSON
        |
        v
build-time action packer
        |
        v
compact C action tables
        |
        v
ESP32 action player writes csm parameter values
```

The current ESP32 firmware still uses built-in C actions. This editor is the authoring surface for moving those actions into data files.
