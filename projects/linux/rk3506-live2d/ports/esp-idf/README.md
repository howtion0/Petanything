# ESP-IDF Port

ESP-IDF platform services for ESP32-family targets.

Responsibilities:

- heap and PSRAM-aware allocation hooks
- aligned allocation for Core and renderer buffers
- millisecond tick source
- logging through ESP-IDF logging facilities
- flash filesystem or packed asset access
- cache and DMA buffer constraints
- optional task and mutex wrappers

This port should stay board-neutral. Panel pins, reset sequences, and display
timing belong to board profiles and display drivers.

Relationship to the older `ports/esp32` placeholder:

```text
ports/esp-idf   concrete ESP-IDF OS/platform port
ports/esp32     broad ESP32-family notes and compatibility placeholder
```
