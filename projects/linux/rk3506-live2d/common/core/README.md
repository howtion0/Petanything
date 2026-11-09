# core

Core backends live here.

The default backend should be an open Cubism Core-compatible implementation. This layer must stay independent from renderers, LVGL, OpenGL, display drivers, filesystems, board profiles, and application code.

Planned layout:

```text
core/
  purism/       Open-source Core backend.
  official/     Optional official binary backend, if supplied by the user.
  include/      Public compatibility headers.
  tests/        Core-only tests.
```

