# PetAnything 集成说明：ESP32-S3 自研 AMOLED 硬件草案

保留原有硬件规格、BOM、引脚／连接器表、机械参考点和固件初始化头文件。逐文件来源见 `provenance/esp32s3-amoled-hardware.json`；原始本机位置见 `.local/imports/esp32s3-amoled-hardware.json`。

这是 **KD017HVOSN005-C000 / CO5300 + FT3168** 自研板设计草案，不能直接当成 Waveshare V1 或 V2 的配置使用。历史规格里的 V2 触摸描述与当前帧动画工程的 CST820 基线不同，未在此次整理中替换或认定其正确性。

没有导入生成报告、导出物、缓存和网页对话接力文档。生产原理图、PCB 布局和机械叠层仍未完成；本轮没有进行电气验证、生成 PCB 或制造文件。此目录用于保存设计依据，不计入已适配板卡。

