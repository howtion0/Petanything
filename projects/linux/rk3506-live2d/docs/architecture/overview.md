# Architecture Overview

OpenLive2D SDK is split into independent layers. Each layer owns one responsibility and talks to adjacent layers through narrow interfaces.

## Core Layer

`common/core/` provides a Cubism Core-compatible ABI/API surface.

Responsibilities:

- Load and initialize `.moc3` binary model data.
- Evaluate parameters into drawable vertices, opacity, render order, masks, and colors.
- Expose Core-compatible functions used by the framework layer.
- Stay independent from the renderer, display system, filesystem, and OS.

Default backend:

- PurismCore, patched for compatibility with Cubism Native Framework 5-r.5 dynamic drawable flag behavior.

Possible future backends:

- `purism`: open-source default.
- `official`: optional official binary core, where licensing permits.
- `test`: deterministic fake core for tests.

## Framework Layer

`common/framework/` owns Live2D runtime behavior above Core.

Responsibilities:

- Parse `model3.json`.
- Load `.moc3`, texture metadata, motions, expressions, physics, pose, and user data.
- Update parameters per frame.
- Run motion, expression, physics, eye blink, breath, lip-sync, and look input.
- Submit drawable data to a renderer.

The framework should be trim-friendly. Embedded targets can disable expensive features at build time.

## Renderer Layer

`common/renderers/` converts evaluated drawables into pixels or hardware draw commands.

Responsibilities:

- Sort drawables by render order.
- Apply texture sampling, UVs, opacity, blending, culling, masks, multiply colors, and screen colors.
- Render into a display surface, framebuffer, texture, or hardware layer.

Renderer choices are target-specific. LVGL is one renderer family, not a core dependency.

## Display Layer

`common/display/` owns final presentation.

Responsibilities:

- Provide framebuffer or scanout targets.
- Handle pixel format, buffer swapping, flush callbacks, and display timing.
- Integrate with Linux fbdev/DRM/SDL, LVGL display drivers, MCU LCD controllers, or custom hardware.

## Port Layer

`ports/` owns platform services.

Responsibilities:

- Memory allocation hooks.
- Time/tick functions.
- File and asset access.
- Logging.
- Optional threading and synchronization.
- Compiler and CPU feature selection.

## Board Layer

`boards/` owns product/board profiles.

Responsibilities:

- Choose CPU architecture and toolchain.
- Select enabled SDK components.
- Set memory budgets and display capabilities.
- Provide board-specific defaults for renderer, display, and modules.

