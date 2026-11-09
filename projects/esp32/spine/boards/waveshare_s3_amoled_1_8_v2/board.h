#pragma once
#include "lvgl.h"
lv_display_t *osp_board_init(void);

/* BSP 2.0.3 exposes no button service; board-local GPIO0 BOOT extension. */
bool osp_board_boot_pressed(void);
