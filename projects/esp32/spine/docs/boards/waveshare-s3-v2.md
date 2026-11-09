# Waveshare ESP32-S3-Touch-AMOLED-1.8 V2

- ESP32-S3R8、240MHz、16MB Flash、8MB八线PSRAM。
- CO5300 QSPI；物理368×448，逻辑横屏448×368。
- CST820：本BSP以CST816S兼容驱动访问0x15，实测ID183。
- ESP-IDF5.5.5；BSP waveshare/esp32_s3_touch_amoled_1_8 2.0.3。
- BOOT GPIO0，30ms去抖；屏幕 Next action 共用顺序游标；PWR原行为保留；IMU关闭。
- 开机wait，动作一次后wait。八动作attack/die/move/reload/s/victory/victoryloop/wait。
- 当前角色六花；同项目保留原百合铃与早期简化六花。

源码：boards/waveshare_s3_amoled_1_8_v2，演示main/main.c。构建输出仍叫 openspine_yurine.bin，是历史工程名，并不表示选错角色。16MB分区表见 partitions.csv。不要复制V1的SH8601和触摸引脚。

六花当前显示比原全动作fit放大1.3倍，站立角色更大。胜利动作三个20Hz预览帧碰边；若新板要求全动作严格不裁切，应重新计算fit或在应用添加视图移动，而不是偷偷改变模型比例。
