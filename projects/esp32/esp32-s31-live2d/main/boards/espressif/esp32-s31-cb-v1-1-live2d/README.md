> Current code uses ST7796U 480x320 SPI with SCREEN_BRINGUP_ONLY=1. Touch is deferred and audio uses NoAudioCodec. The RGB-panel notes below are historical. See the project INTEGRATION.md.

# ESP32-S31 CB V1.1 + WKS43WV067-WCT Live2D

This board variant targets the Huiqin ESP32-S31 CB V1.1 and the 800x480
WKS43WV067-WCT RGB16/GT1151 display. It is separate from the Espressif
ESP32-S31-Korvo-1 definition because the audio and display pin multiplexing is
different.

The first milestone is ATRI Live2D. XiaoZhi conversation and Klee assets are
the next stage after physical display/render validation.

```sh
./build-live2d.sh
```

The RGB timing follows the supplied WKS43WV067-WCT STM32F429 reference:
HSW/HBP/HFP = 48/88/40, VSW/VBP/VFP = 3/32/13, and PCLK = 9.9 MHz.
LCD_RST is GPIO60, LCD1 LED_CTR/backlight is GPIO37, and TP_RST is GPIO39. GT1151 shares
I2C GPIO0/1 with ES8389 and uses its default address.

The dual-model image embeds both the original ATRI and Klee assets. Because the
combined application is about 6.2 MiB, `partitions/live2d-16m.csv` uses one 12 MiB
factory application slot and a 3.875 MiB asset slot instead of two OTA slots.
