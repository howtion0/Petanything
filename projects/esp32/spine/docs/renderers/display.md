# RGB565+A8、LVGL 与显示

模型颜色纹理和 Alpha 分开读取。软件渲染同步把它们混合到不透明 RGB565 帧缓冲。显示只传 RGB565，不把 A8 送到面板。不要把平面 RGB565+A8 文件当作 LVGL 自带交错图像格式。

LVGL 9 用 lv_image_dsc_t：header.magic=LV_IMAGE_HEADER_MAGIC，cf=LV_COLOR_FORMAT_RGB565，w/h 是画布尺寸，stride=width*2，data_size=width*height*2，data 指向帧缓冲。描述符和像素必须活到 LVGL 不再读取。lv_image_set_src 不复制整张图。LVGL 8 API 不同，需要适配，不能仅改 include。

外部任务调用 LVGL 要取得对应端口的锁；Waveshare 使用 bsp_display_lock/unlock。CPU1只渲染，CPU0显示和触摸；当前三帧队列在 lv_refr_now 同步刷新完成后才归还旧帧。移植为异步 flush 时必须以真正 DMA 完成作为释放依据。

面板 SPI 字节序交换、旋转、cache clean 和 DMA 可访问内存限制都属于 board/display 层。原图和触摸坐标必须采用同一旋转关系。不要为修正屏幕方向而镜像脸部骨架。

当前板逻辑448×368，物理368×448。两个11776字节内部DMA条带承担旋转输出，PSRAM画布不能被假定在任意平台可直接DMA。裸机也可以不用LVGL，直接实现同步提交 RGB565 的 hook。
