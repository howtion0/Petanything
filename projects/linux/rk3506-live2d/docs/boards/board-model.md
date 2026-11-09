# Board Model

Board profiles describe a physical or virtual target. They should not contain Live2D runtime logic.

`boards/` follows a board-first organization model similar to OpenMV. Different boards, hardware revisions, default build combinations, and artifact conventions should be managed from the matching board directory.

## Board Profile Contents

Each board directory is expected to define:

```text
board metadata
toolchain defaults
CPU architecture
memory limits
display resolution
pixel format
default renderer
default display backend
enabled modules
driver choices
asset storage policy
```

## Suggested Files

```text
boards/<board>/
  README.md
  board.config.md
  memory-map.md
  display.md
  features.md
  variants/
    default/
    lvgl/
    opengl/
    hwaccel/
  builds/
    README.md
  artifacts/
    README.md
```

Actual build fragments can be added later after the first implementation target is chosen.

## Variants

Use variants for different board-level build combinations.

Examples:

```text
boards/linux-x86_64/variants/opengl_sdl/
boards/linux-x86_64/variants/lvgl_sdl/
boards/stm32h743-disco/variants/lvgl_soft/
boards/stm32h743-disco/variants/dma2d_ltdc/
```

Variants can select:

- renderer
- display backend
- enabled modules
- acceleration path
- memory budget
- asset storage policy
- debug/release behavior

## Artifacts

Compiled binaries should normally be emitted to build output directories, not committed inside `boards/`.

Recommended output naming:

```text
build-<board>-<variant>/
build/<board>/<variant>/
```

`boards/<board>/artifacts/` should document expected artifact names, flash layout, packaging steps, and deployment commands. It should not become a dump folder for generated binaries.

## Board Selection Rule

A board profile should answer:

- What CPU and compiler are used?
- Is the target 32-bit or 64-bit?
- Is there an FPU?
- Is there an OS?
- How much RAM can Live2D use?
- Where are model assets stored?
- What display path is available?
- Which renderer is realistic for the hardware?
- Which variants are supported?
- Where should build artifacts be emitted?
