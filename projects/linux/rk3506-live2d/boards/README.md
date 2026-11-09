# boards

Board profiles select the final SDK configuration.

Each board should document:

- CPU and architecture
- toolchain
- memory budget
- display resolution and pixel format
- default renderer
- default display backend
- enabled modules
- required drivers
- asset storage method

Board profiles should not contain runtime logic.

Current profiles:

```text
linux-x86_64          desktop reference and validation target
linux-fbdev           embedded Linux framebuffer placeholder
stm32h743-disco       STM32 LCD placeholder
esp32s3-lcd           ESP32-S3 LCD placeholder
esp32s3-touch-lcd-2   Waveshare ESP32-S3-Touch-LCD-2 board profile
esp32s3-touch-amoled-1-8 Waveshare ESP32-S3-Touch-AMOLED-1.8 board profile
esp32c3-round-240     ESP32-C3 class 240x240 round-screen scaffold
esp32p4               ESP32-P4 class LCD scaffold
```
