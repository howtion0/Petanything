# tests

Tests should cover each layer independently.

Planned groups:

```text
core/        Core compatibility and numerical checks.
framework/   Runtime loading and update behavior.
renderers/   Renderer ordering, masks, blending, and screenshots.
ports/       Allocation, time, file, and logging adapters.
boards/      Configuration validation.
```

Core and framework tests should be runnable without a display.

