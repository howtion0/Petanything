# tools

Development tools live here.

Planned tools:

- Core output probe.
- Core comparison runner.
- Action editor WebUI.
- Asset packer.
- Model distillation tool.
- Model metadata inspector.
- Renderer screenshot comparison utility.
- Board configuration generator.

Tools may depend on host OS features and do not need to be embedded-target portable.

## Current Tools

```text
core_probe/       Core geometry and drawable output probe.
action_editor/    Standalone WebUI for composing parameter-keyframe actions with native preview helpers.
model_distill/   Host-side Live2D runtime resource distillation.
```

`model_distill` owns its Python virtual environment and dependencies locally.
Do not import it from runtime layers.

`model_distill` can now emit renderer-ready raw textures:

```text
RGB565 color plane + A8 alpha plane
```

Use it for low-memory LVGL/MCU resource packages:

```bash
cd tools/model_distill
PYTHONPATH=. python -m openlive2d_model_distill \
  --source ../../assets/resources/ATRI \
  --output ../../assets/resources \
  --profile lvgl \
  --texture-max 512 \
  --texture-format both
```

See [model_distill/README.md](model_distill/README.md) for the raw file layout,
manifest fields, and memory estimates.
