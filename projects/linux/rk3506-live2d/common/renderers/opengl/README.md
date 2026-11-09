# OpenGL Renderer

Reference renderer for desktop and embedded Linux.

Purpose:

- Match existing Cubism Native Framework visual behavior.
- Provide screenshot-based regression checks.
- Serve as the comparison target for LVGL and software renderers.

## Layout

```text
renderers/opengl/
  cubism-native/Rendering/OpenGL/   OpenGL backend adapted from Cubism Native Framework.
```

The framework layer keeps generic renderer abstractions. This directory owns the concrete OpenGL backend.
