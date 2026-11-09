# renderers

Renderer backends convert framework drawable data into pixels or hardware commands.

Current planned backends:

```text
lvgl/       LVGL-oriented rendering path.
opengl/     Desktop and embedded Linux reference renderer.
software/   CPU framebuffer renderer.
null/       No-output renderer for tests and bring-up.
```

Renderers must not parse model files or own motion/physics logic.

