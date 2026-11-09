# Renderer Guide

Renderer backends consume evaluated drawable data from the framework and produce pixels or draw commands.

## Renderer Contract

A renderer receives:

- drawable count
- render order
- texture index
- vertex positions
- UV coordinates
- triangle indices
- opacity
- constant flags
- dynamic flags
- mask lists
- blend mode
- multiply color
- screen color

The renderer owns:

- draw ordering
- clipping mask generation
- texture binding or sampling
- alpha blending
- culling
- render target selection

## Renderer Families

### OpenGL

Desktop and embedded Linux validation target. Good for visual parity checks.

### LVGL Soft

LVGL integration path for devices where LVGL owns the display. This may require a software textured triangle rasterizer and mask implementation.

### Software

Pure CPU renderer targeting a framebuffer. Useful for portability and tests, but performance must be measured carefully.

### Hardware 2D

Board-specific renderer using DMA2D, GPU2D, PXP, RGA, or similar accelerators.

### Null

Renderer that consumes drawables without drawing. Useful for core/framework tests and very early ports.

## LVGL Strategy

There are two valid LVGL approaches:

1. LVGL owns the final framebuffer and Live2D renders into an LVGL canvas or image buffer.
2. Live2D renders through hardware/OpenGL while LVGL renders UI overlays.

The SDK should support both. Small MCU targets will likely start with LVGL soft or hardware 2D. Linux validation can use LVGL over SDL.

