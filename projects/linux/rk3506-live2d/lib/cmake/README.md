# cmake

Lib-layer CMake fragments live here.

The long-term pattern should mirror OpenMV's per-library `.mk` files: each library owns its source list and public include paths, while board/port configuration decides whether it is enabled.

Planned files:

```text
openlive2d_libs.cmake
```

