# Porting Guide

Porting means adapting OpenLive2D SDK to a new OS, RTOS, bare-metal target, or hardware platform.

## Port Responsibilities

A port provides platform services:

- allocation and free
- aligned allocation if required by Core
- clock and frame delta time
- logging
- asset read access
- optional threading
- optional mutexes
- compiler attributes and visibility
- crash/assert handling

## Minimal Port

The smallest useful port supports:

- memory allocation
- reading a `.moc3` buffer
- running model update
- logging errors
- no renderer, using the null renderer

This is the first target for small 32-bit devices.

## Display Port

A display-capable port additionally provides:

- framebuffer or drawing target
- pixel format conversion rules
- flush or swap behavior
- optional double buffering
- optional cache flush
- optional DMA/GPU acceleration hooks

## Porting Order

1. Build Core only.
2. Load a `.moc3` and update parameters.
3. Add framework model loading.
4. Add null renderer tests.
5. Add software or LVGL renderer.
6. Add hardware display driver.
7. Optimize memory and frame time.

