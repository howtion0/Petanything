# ports

Ports adapt the SDK to an OS, RTOS, or bare-metal environment.

Port responsibilities:

- memory allocation
- aligned allocation
- time and frame delta
- logging
- file or asset access
- optional threading and synchronization
- compiler/toolchain quirks

Ports should avoid depending on specific board hardware.

Current port folders:

```text
linux       implemented host build support
esp-idf     ESP-IDF scaffold for ESP32-family targets
esp32       broad ESP32-family notes placeholder
stm32       STM32 placeholder
rtthread    RT-Thread placeholder
zephyr      Zephyr placeholder
baremetal   smallest-port placeholder
```
