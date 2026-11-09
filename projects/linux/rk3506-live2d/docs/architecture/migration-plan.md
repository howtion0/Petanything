# Migration Plan

This SDK will be populated from the working PurismCore-based prototype in stages.

## Stage 1: Skeleton

- Create SDK directory structure.
- Document layer boundaries.
- Define board, renderer, display, and port concepts.
- Keep implementation out until layout is agreed.

## Stage 2: Core Import

- Import PurismCore into `common/core/purism`.
- Keep the Cubism Core compatibility header isolated.
- Preserve the dynamic flag compatibility patch.
- Add core-only probe tests.

Status: done for the first reference path.

## Stage 3: Desktop Reference Target

- Add `boards/linux-x86_64`.
- Add `ports/linux`.
- Add OpenGL renderer reference path.
- Compare visual output with the current demo.

Status: buildable. OpenGL renderer code is isolated under `common/renderers/opengl/cubism-native`.

## Stage 4: LVGL Path

- Add LVGL display validation on desktop through SDL.
- Decide whether LVGL soft renderer or hardware-backed LVGL overlay is the first embedded path.

## Stage 5: Small Target Path

- Add `baremetal` and `null` renderer build.
- Add memory budget documentation.
- Add first MCU board profile.
