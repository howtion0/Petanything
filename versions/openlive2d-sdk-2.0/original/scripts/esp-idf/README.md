# ESP-IDF Environment

Use this entry point for ESP-IDF handoff builds:

```bash
. scripts/esp-idf/export.sh
idf.py --version
```

Resolution order:

```text
1. OPENLIVE2D_IDF_PATH, if set
2. openlive2dsdk/third_party/esp-idf
3. /home/howtion/.espressif/v5.5.4/esp-idf-nogit
```

The verified baseline for Waveshare ESP32-S3-Touch-LCD-2 is ESP-IDF `5.5.4`.
The SDK-local `third_party/esp-idf` directory is intentionally ignored by git,
because the framework source is large and the toolchain under `~/.espressif`
is much larger.
