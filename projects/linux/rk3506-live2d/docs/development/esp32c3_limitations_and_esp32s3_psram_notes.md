# ESP32-C3 Limitations And ESP32-S3 PSRAM Notes

Date: 2026-06-18

## Purpose

This note records why the `1.28inch_ESP32-2424S012` ESP32-C3 board should not
be carried forward as the ATRI Live2D target, and what to reuse when moving the
work to an ESP32-S3 board with PSRAM.

No ESP32-C3 example is kept in the SDK. This document is only a technical record
for future ESP32-S3 work.

## ESP32-C3 Result

The C3 board was useful for validating basic hardware access:

```text
GC9A01 240x240 SPI LCD
CST816D I2C touch
USB serial flashing and logging
touch coordinates as a replacement for desktop mouse input
```

It is not a practical target for the current ATRI Live2D profile because no
usable PSRAM heap was available.

Runtime evidence:

```text
external heap caps: spiram_free=0 spiram_largest=0
heap before Live2D: internal≈304KB spiram=0
```

Board evidence:

```text
/run/media/howtion/thinkplus/live2d/1.28inch_ESP32-2424S012/5-Schematic/ESP32-2424S012-V1.0.png
```

The schematic does not show a separate PSRAM device. In the local ESP-IDF tree,
the ESP32-C3 target also does not advertise `SOC_SPIRAM_SUPPORTED`.

## ATRI Memory Requirements

The smallest checked-in ATRI LVGL package still has allocations beyond C3
internal RAM:

```text
ATRI_lvgl_256/ATRI.moc3                                492,928 bytes
ATRI_lvgl_256 texture RGB565                           131,072 bytes
ATRI_lvgl_256 texture A8                                65,536 bytes
ATRI model buffer                                      ~140-151 KB
240x240 RGB565 canvas                                  115,200 bytes
120x120 RGB565 canvas                                   28,800 bytes
```

The current Core lifecycle uses `csmReviveMocInPlace`, which requires the moc
data to be writable and long-lived. That means `ATRI.moc3` cannot simply stay as
read-only flash data with the current public API.

Conclusion:

```text
ESP32-C3 without PSRAM is not suitable for ATRI_lvgl_256.
Move ATRI hardware work to ESP32-S3 with real PSRAM.
```

## Local ESP-IDF Installations

Detected local ESP-IDF trees:

```text
/home/howtion/.esp/v5.4.3/esp-idf
/home/howtion/.espressif/v5.5.4/esp-idf
/home/howtion/.espressif/v5.5.4/esp-idf-nogit
/home/howtion/.espressif/v6.0/esp-idf
/home/howtion/esp/esp-idf
```

The C3 tests used this tree successfully:

```text
/home/howtion/.espressif/v5.5.4/esp-idf-nogit
```

Use it first for S3 bring-up unless a newer IDF is required.

## ESP32-S3 PSRAM References

Targets in the local IDF tree that declare `SOC_SPIRAM_SUPPORTED` include:

```text
esp32
esp32s2
esp32s3
esp32c5
esp32c61
esp32p4
```

Useful S3 and PSRAM source references:

```text
/home/howtion/.espressif/v5.5.4/esp-idf-nogit/components/soc/esp32s3/include/soc/soc_caps.h
/home/howtion/.espressif/v5.5.4/esp-idf-nogit/components/soc/esp32s3/include/soc/Kconfig.soc_caps.in
/home/howtion/.espressif/v5.5.4/esp-idf-nogit/components/esp_psram/Kconfig
/home/howtion/.espressif/v5.5.4/esp-idf-nogit/components/esp_psram/Kconfig.spiram.common
/home/howtion/.espressif/v5.5.4/esp-idf-nogit/components/esp_psram/esp32s3/Kconfig.spiram
/home/howtion/.espressif/v5.5.4/esp-idf-nogit/components/esp_psram/esp32s3/esp_psram_impl_octal.c
/home/howtion/.espressif/v5.5.4/esp-idf-nogit/components/esp_psram/include/esp_psram.h
```

Useful IDF PSRAM test app:

```text
/home/howtion/.espressif/v5.5.4/esp-idf-nogit/components/esp_psram/test_apps/psram/
```

Useful S3 PSRAM config examples:

```text
/home/howtion/.espressif/v5.5.4/esp-idf-nogit/components/esp_psram/test_apps/psram/sdkconfig.ci.esp32s3_octal_release
/home/howtion/.espressif/v5.5.4/esp-idf-nogit/components/esp_psram/test_apps/psram/sdkconfig.ci.esp32s3_octal_advanced
/home/howtion/.espressif/v5.5.4/esp-idf-nogit/components/esp_psram/test_apps/psram/sdkconfig.ci.esp32s3_quad_release
/home/howtion/.espressif/v5.5.4/esp-idf-nogit/components/esp_psram/test_apps/psram/sdkconfig.ci.esp32s3_quad_advanced
```

## Suggested S3 Starting Config

Start with the actual module's PSRAM mode. For an octal PSRAM S3 module:

```text
CONFIG_IDF_TARGET="esp32s3"
CONFIG_SPIRAM=y
CONFIG_SPIRAM_MODE_OCT=y
CONFIG_SPIRAM_SPEED_80M=y
CONFIG_SPIRAM_USE_CAPS_ALLOC=y
CONFIG_SPIRAM_IGNORE_NOTFOUND=n
CONFIG_COMPILER_OPTIMIZATION_PERF=y
```

For quad PSRAM, use the matching `esp32s3_quad_*` sdkconfig examples above.

## S3 Bring-Up Checklist

1. Create a new S3 example, for example `examples/esp32s3_round_lcd_psram/`.
2. Verify PSRAM first with a minimal diagnostic app.
3. Log both `heap_caps_get_free_size(MALLOC_CAP_SPIRAM)` and
   `heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM)`.
4. Bring up LCD and touch before adding Live2D.
5. Start ATRI with `ATRI_lvgl_256`.
6. Allocate moc/model/canvas from `MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT`.
7. Keep SPI LCD DMA transfer buffers in internal DMA-capable memory.
8. Start with a 120x120 or 160x160 RGB565 canvas, then test 240x240.
9. Treat only ATRI output as success.

Expected success markers:

```text
Live2D model ready: ATRI_lvgl_256
frame N live2d=ATRI_lvgl_256 mode=textured-atri draw=ok
```
