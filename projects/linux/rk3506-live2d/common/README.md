# common

Shared SDK runtime code, shared contracts, and shared sample code live here.

This directory is for OpenLive2D code that is reused by multiple SDK targets but is not a third-party dependency and is not a board-specific hardware driver.

## Layout

```text
common/
  core/        Cubism Core compatibility layer and Core backends.
  framework/   Live2D runtime layer.
  renderers/   Renderer backends such as OpenGL, LVGL, software, and null.
  display/     Display output backends such as SDL, fbdev, DRM, LVGL, and MCU LCD.
  assets/       Common asset loading abstractions.
  platform/     Common platform-facing helpers.
  rendering/    Common renderer-facing data contracts.
  samples/      Shared sample application code.
```

`common/` may contain concrete backend directories, but each backend must remain isolated under its own folder such as `common/renderers/opengl` or `common/display/lvgl`.
