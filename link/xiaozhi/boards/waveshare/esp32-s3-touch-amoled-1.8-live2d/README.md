# Waveshare ESP32-S3-Touch-AMOLED-1.8 V1 + ATRI

This variant targets **V1: SH8601 + FT3168**, with QMI8658, ES8311 and
AXP2101. It uses ESP-IDF 5.5.5, 16 MB flash and 8 MB octal PSRAM. It must not
be flashed to the CO5300/CST820 V2 board.

Build from the project root with `./build-live2d.sh`. The unique firmware
identity is `esp32-s3-touch-amoled-1.8-live2d`; stock firmware/assets updates
must not replace this custom build.

## Interaction

- Outside dialogue, retain the original ATRI touch actions and QMI8658 tilt,
  shake and gaze behavior. The runtime owns the original IMU calibration.
- A short BOOT click toggles dialogue. During dialogue, touch and its original
  tap feedback remain available, while QMI8658 tilt/gyro input is ignored; the
  mouth is driven by speaker PCM. Stale mouth samples close the mouth after
  200 ms.
- Keep XiaoZhi's startup BOOT provisioning shortcut, hotspot setup and
  activation/error text. No SSID is erased by the dialogue toggle.
- PWR remains the PMIC power button. This variant omits the stock idle
  shutdown/dimming timers so idle character interaction stays available.

## Rendering and resource ownership

The board alone initializes I2C0, the TCA9554, PMIC, ES8311 and SH8601 QSPI.
`Live2DInput` polls FT3168 and QMI8658 through this shared master bus; it never
installs a second bus or a second touch reader.

The character and system UI use a single 448 × 368 LVGL display. Its only
flush callback rotates each partial rectangle into a DMA strip using the
original V1 mapping:

```
physical[py][px] = logical[px][447 - py]
touch.logical_x = 447 - touch.physical_y
touch.logical_y = touch.physical_x
```

RGB565 is swapped exactly once in that flush callback. DMA completion is
awaited before the strip is reused. The renderer never writes the panel.
It produces native-endian RGB565 into two PSRAM frames (644 KiB total).
Publishing switches the LVGL image under the LVGL lock. The configuration
pins LVGL to one synchronous software draw unit with `LV_OS_NONE`, so the
old image can only be reused after LVGL has finished reading it. Do not
enable asynchronous drawing without changing this buffer ownership scheme.

The render worker has a 20 KiB stack and priority 1, uses the original
180 ms idle cadence, and targets 100 ms during dialogue. It yields even
when rendering misses that target. Every 30 frames it logs frame time,
internal/PSRAM free memory and stack high-water mark. No frame-rate target
is a claim of measured hardware performance.

Audio initialization precedes model allocation. The board releases the render
worker when network startup begins, so offline Wi-Fi retries do not delay the
character. Model/frame allocation
failure keeps the system UI available and reports the failure. The image
cache is limited to 64 KiB. `partitions/live2d-16m.csv` retains the full 16 MiB
flash layout with two 0x4f0000-byte application slots and a 6 MiB resource
partition. It preserves the original Live2D firmware's 24 KiB NVS region.

## Hardware validation

Check first-boot provisioning and activation text, BOOT entry/exit while
listening and speaking, voice playback/mouth closure, idle touch/tilt/shake,
holding touch while leaving dialogue, Wi-Fi reconnect, PWR shutdown/restart,
and USB/battery operation. Check render timing, stack high-water marks and
audio underruns before increasing the frame rate.
