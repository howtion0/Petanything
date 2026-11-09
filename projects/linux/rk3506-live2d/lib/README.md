# lib

Reusable internal libraries live here.

Use `lib/` for SDK-owned reusable implementations. Keep board-specific code in `boards/`, hardware drivers in `drivers/`, platform glue in `ports/`, and full third-party source trees in `third_party/`.

## Layout

```text
lib/
  cmake/        Lib-layer build fragments.
  hwaccel/      Hardware acceleration abstraction and reusable backend adapters.
  math/         SDK math helpers that are not framework-specific.
  raster/       Reusable software rasterization, mask, and texture sampling code.
  containers/   Small SDK containers and utility structures.
  memory/       Reusable allocators, pools, arenas, and scratch buffers.
  codecs/       Image and asset decoder wrappers.
  vendor/       Thin wrappers around vendor libraries kept in third_party/.
```

## Relationship With Other Layers

```text
renderers/*   -> may use lib/hwaccel, lib/raster, lib/math
display/*     -> may use lib/hwaccel and lib/memory
drivers/*     -> implements hardware-specific hooks
ports/*       -> provides OS/CPU services
common/*      -> defines shared data contracts
third_party/* -> stores full external source trees
```

Each library directory should eventually own its own build fragment, following the OpenMV style where libraries such as `imlib` and `tflm` declare their own source lists.
