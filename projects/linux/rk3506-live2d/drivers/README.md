# drivers

Hardware support helpers live here.

Examples:

- touch controller
- backlight
- storage
- DMA2D or GPU2D helper
- panel reset and power sequencing
- camera or tracking input

Drivers should be selected by board profiles and should use services from `ports/`.

Current display-related scaffolds:

```text
drivers/panel/             panel reset, power, timing, and bus helpers
drivers/display/esp_lcd/   ESP-IDF esp_lcd integration placeholder
```
