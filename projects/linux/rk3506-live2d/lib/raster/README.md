# raster

Reusable software rasterization and compositing algorithms.

This layer is renderer-independent. Renderers may use it for CPU fallback or for targets without GPU support.

## Layout

```text
raster/
  core/      Shared raster data structures and helpers.
  software/  CPU rasterization implementation.
  mask/      Mask composition helpers.
  texture/   Texture sampling helpers.
```

