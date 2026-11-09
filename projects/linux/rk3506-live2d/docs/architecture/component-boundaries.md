# Component Boundaries

This document defines what each layer may and may not depend on.

## Allowed Dependencies

```text
framework -> core
framework -> ports
framework -> modules
renderer  -> framework drawable view
renderer  -> display
display   -> ports
drivers   -> ports
boards    -> selects everything
examples  -> public SDK APIs
tests     -> all testable layers
```

## Forbidden Dependencies

```text
core      -> framework
core      -> renderer
core      -> display
core      -> boards
framework -> concrete display hardware
renderer  -> motion/physics parser internals
display   -> model3/moc3 parsing
ports     -> application logic
boards    -> runtime logic
```

## Reasoning

This separation keeps the SDK portable. A 32-bit MCU target should be able to compile Core and Framework without pulling in OpenGL, SDL, POSIX, or LVGL unless explicitly selected.

