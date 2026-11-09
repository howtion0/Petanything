#include "board.h"
#include "driver/gpio.h"
#include "bsp/esp-bsp.h"
#include "bsp/display.h"
#include "esp_lcd_touch.h"
#include "bsp/touch.h"
#include "esp_lvgl_port.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_io.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#define PHYS_W 368
#define PHYS_H 448
#define ROWS 16
static esp_lcd_panel_handle_t panel;
static esp_lcd_panel_io_handle_t io;
static esp_lcd_touch_handle_t touch;
static SemaphoreHandle_t done;
static uint16_t *dma[2];
static bool tx_done(esp_lcd_panel_io_handle_t i,esp_lcd_panel_io_event_data_t *e,void *ctx){BaseType_t wake=pdFALSE;xSemaphoreGiveFromISR(done,&wake);return wake==pdTRUE;}
/* The full LVGL draw buffer is logical landscape. Rotate into physical strips,
   alternate internal DMA buffers, and never overwrite an in-flight strip. */
static void flush(lv_display_t *d,const lv_area_t *a,uint8_t *px){
 const uint16_t *src=(const uint16_t*)px;int idx=0;
 for(int py=0;py<PHYS_H;py+=ROWS){int rows=PHYS_H-py;if(rows>ROWS)rows=ROWS;
  uint16_t *out=dma[idx];
  for(int x=0;x<PHYS_W;x++)for(int y=0;y<rows;y++){
   int lx=PHYS_H-1-(py+y),ly=x;
   uint16_t c=src[ly*448+lx];out[y*PHYS_W+x]=(c>>8)|(c<<8);
  }
  if(py>0)configASSERT(xSemaphoreTake(done,pdMS_TO_TICKS(1000))==pdTRUE);
  ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(panel,0,py,PHYS_W,py+rows,out));idx^=1;
 }
 configASSERT(xSemaphoreTake(done,pdMS_TO_TICKS(1000))==pdTRUE);lv_display_flush_ready(d);
}
static void touch_read(lv_indev_t *dev,lv_indev_data_t *data){uint16_t x,y,strength;uint8_t count=0;esp_lcd_touch_read_data(touch);bool pressed=esp_lcd_touch_get_coordinates(touch,&x,&y,&strength,&count,1);data->state=pressed?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;if(pressed){data->point.x=447-y;data->point.y=x;}}
lv_display_t *osp_board_init(void){
 gpio_config_t boot_cfg={.pin_bit_mask=1ULL<<GPIO_NUM_0,.mode=GPIO_MODE_INPUT,.pull_up_en=GPIO_PULLUP_ENABLE,.pull_down_en=GPIO_PULLDOWN_DISABLE,.intr_type=GPIO_INTR_DISABLE};
 ESP_ERROR_CHECK(gpio_config(&boot_cfg));
 bsp_display_config_t dc={0};ESP_ERROR_CHECK(bsp_display_new(&dc,&panel,&io));
 bsp_touch_config_t tc={0};ESP_ERROR_CHECK(bsp_touch_new(&tc,&touch));
 done=xSemaphoreCreateBinary();configASSERT(done);
 for(int i=0;i<2;i++){dma[i]=heap_caps_malloc(PHYS_W*ROWS*2,MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA);configASSERT(dma[i]);}
 esp_lcd_panel_io_callbacks_t cbs={.on_color_trans_done=tx_done};ESP_ERROR_CHECK(esp_lcd_panel_io_register_event_callbacks(io,&cbs,NULL));
 lvgl_port_cfg_t lc=ESP_LVGL_PORT_INIT_CONFIG();lc.task_affinity=0;lc.task_max_sleep_ms=10;ESP_ERROR_CHECK(lvgl_port_init(&lc));
 bsp_display_lock(0);
 lv_display_t *d=lv_display_create(448,368);lv_display_set_color_format(d,LV_COLOR_FORMAT_RGB565);
 void *draw=heap_caps_malloc(448*368*2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);configASSERT(draw);
 lv_display_set_buffers(d,draw,NULL,448*368*2,LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,flush);
 lv_indev_t *in=lv_indev_create();lv_indev_set_type(in,LV_INDEV_TYPE_POINTER);lv_indev_set_display(in,d);lv_indev_set_read_cb(in,touch_read);
 bsp_display_unlock();ESP_ERROR_CHECK(bsp_display_brightness_set(65));
 ESP_LOGI("openspine_board","V2 CO5300/CST820 landscape 448x368; CPU0 LVGL; DMA 2x%u bytes",PHYS_W*ROWS*2);return d;
}

bool osp_board_boot_pressed(void){return gpio_get_level(GPIO_NUM_0)==0;}
