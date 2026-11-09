#include "openspine/openspine.h"
#include "board.h"
#include "fit.h"
#include "model_config.h"
#include "bsp/esp-bsp.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include <string.h>
#include <stdlib.h>
extern const uint8_t skel_start[] asm(MODEL_SKEL_START);
extern const uint8_t skel_end[] asm(MODEL_SKEL_END);
extern const uint8_t atlas_start[] asm(MODEL_ATLAS_START);
extern const uint8_t atlas_end[] asm(MODEL_ATLAS_END);
extern const uint8_t rgb_start[] asm("_binary_texture_rgb565_start");
extern const uint8_t alpha_start[] asm("_binary_texture_a8_start");
static osp_player *player;
static QueueHandle_t ready,available,commands;
enum { CANVAS_COUNT = 3 };
/* Displayed, queued, and rendering frames retain separate ownership. */
static uint16_t *canvas[CANVAS_COUNT];
static lv_image_dsc_t images[CANVAS_COUNT];
static lv_obj_t *image,*label;
static lv_display_t *display;
static const char *TAG="openspine";
typedef struct {int index,action;uint32_t render_us;} frame_t;
static void *model_alloc(size_t n){return heap_caps_malloc(n,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);}
static void next_action_event(lv_event_t *e){int cmd=1;if(xQueueSend(commands,&cmd,0)==pdTRUE)ESP_LOGI(TAG,"Next action requested");}
/* Debounce on CPU0; a held BOOT key emits only one edge. */
static void button_task(void *unused){
 bool stable=osp_board_boot_pressed(),candidate=stable;unsigned samples=0;
 for(;;){bool pressed=osp_board_boot_pressed();
  if(pressed!=candidate){candidate=pressed;samples=1;}else if(samples<3)samples++;
  if(samples>=3 && candidate!=stable){stable=candidate;if(stable){int cmd=1;if(xQueueSend(commands,&cmd,0)==pdTRUE)ESP_LOGI(TAG,"BOOT button: next action requested");}}
  vTaskDelay(pdMS_TO_TICKS(10));
 }
}
static void present_task(void *unused){int current=-1;frame_t f;
 for(;;){xQueueReceive(ready,&f,portMAX_DELAY);int64_t t=esp_timer_get_time();bsp_display_lock(0);
  lv_image_set_src(image,&images[f.index]);lv_obj_invalidate(image);lv_label_set_text_fmt(label,"%s  |  %s",MODEL_NAME,osp_animation_name(player,f.action));lv_refr_now(display);
  bsp_display_unlock();if(current>=0)xQueueSend(available,&current,portMAX_DELAY);current=f.index;
  static unsigned count;if(++count%60==0)ESP_LOGI(TAG,"frame=%u render=%luus present=%lldus SRAM=%u PSRAM=%u",count,(unsigned long)f.render_us,(long long)(esp_timer_get_time()-t),(unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),(unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
 }
}
static void render_task(void *unused){
 int count=osp_animation_count(player),wait=0;for(int i=0;i<count;i++)if(!strcmp(osp_animation_name(player,i),"wait"))wait=i;
 int next_action=(wait+1)%count;int action=wait;float elapsed=0;osp_play(player,action,1);ESP_LOGI(TAG,"CPU%d action %d/%d %s",xPortGetCoreID(),action+1,count,osp_animation_name(player,action));
 int64_t previous=esp_timer_get_time();
 for(;;){int slot,cmd;xQueueReceive(available,&slot,portMAX_DELAY);int64_t start=esp_timer_get_time();float dt=(start-previous)/1000000.0f;previous=start;
  if(xQueueReceive(commands,&cmd,0)==pdTRUE){action=next_action;next_action=(next_action+1)%count;elapsed=0;dt=0;osp_play(player,action,action==wait);ESP_LOGI(TAG,"BUTTON action %d/%d %s",action+1,count,osp_animation_name(player,action));}
  elapsed+=dt;float duration=osp_animation_duration(player,action);
  if(action!=wait && elapsed>duration){
   action=wait;elapsed=0;osp_play(player,action,1);ESP_LOGI(TAG,"action=wait (button action complete)");
  }
  osp_update(player,dt);osp_render(player,canvas[slot],448,368,YURINE_X,YURINE_Y,YURINE_SCALE,0x0863);
  frame_t f={slot,action,(uint32_t)(esp_timer_get_time()-start)};xQueueSend(ready,&f,portMAX_DELAY);vTaskDelay(pdMS_TO_TICKS(2));
 }
}
void app_main(void){
 ESP_LOGI(TAG,"OpenSpineSDK | V2 | RGB565+A8 | landscape 448x368 | IMU disabled");
 display=osp_board_init();osp_set_allocator(model_alloc,free);
 uint16_t *rgb=model_alloc(MODEL_WIDTH*MODEL_HEIGHT*2);uint8_t *alpha=model_alloc(MODEL_WIDTH*MODEL_HEIGHT);configASSERT(rgb&&alpha);memcpy(rgb,rgb_start,MODEL_WIDTH*MODEL_HEIGHT*2);memcpy(alpha,alpha_start,MODEL_WIDTH*MODEL_HEIGHT);
 osp_asset a={skel_start,skel_end-skel_start,(const char*)atlas_start,atlas_end-atlas_start,{rgb,alpha,MODEL_WIDTH,MODEL_HEIGHT}};player=osp_create(&a);configASSERT(player);
 ready=xQueueCreate(1,sizeof(frame_t));available=xQueueCreate(CANVAS_COUNT,sizeof(int));commands=xQueueCreate(16,sizeof(int));configASSERT(ready&&available&&commands);
 for(int i=0;i<CANVAS_COUNT;i++){canvas[i]=model_alloc(448*368*2);configASSERT(canvas[i]);memset(canvas[i],0,448*368*2);images[i].header.magic=LV_IMAGE_HEADER_MAGIC;images[i].header.cf=LV_COLOR_FORMAT_RGB565;images[i].header.w=448;images[i].header.h=368;images[i].header.stride=448*2;images[i].data_size=448*368*2;images[i].data=(const uint8_t*)canvas[i];xQueueSend(available,&i,0);}
 bsp_display_lock(0);lv_obj_t *screen=lv_screen_active();lv_obj_remove_flag(screen,LV_OBJ_FLAG_SCROLLABLE);image=lv_image_create(screen);lv_obj_remove_flag(image,LV_OBJ_FLAG_CLICKABLE);
 label=lv_label_create(screen);lv_obj_set_style_text_color(label,lv_color_white(),0);lv_obj_align(label,LV_ALIGN_TOP_MID,0,8);lv_obj_remove_flag(label,LV_OBJ_FLAG_CLICKABLE);lv_label_set_text(label,MODEL_NAME);
 lv_obj_t *button=lv_button_create(screen);lv_obj_set_size(button,160,28);lv_obj_set_style_pad_all(button,0,0);lv_obj_align(button,LV_ALIGN_BOTTOM_MID,0,0);lv_obj_add_event_cb(button,next_action_event,LV_EVENT_CLICKED,NULL);
 lv_obj_t *button_label=lv_label_create(button);lv_label_set_text(button_label,"Next action");lv_obj_center(button_label);
 bsp_display_unlock();
 configASSERT(xTaskCreatePinnedToCore(button_task,"osp_button",2048,NULL,2,NULL,0)==pdPASS);
 configASSERT(xTaskCreatePinnedToCore(present_task,"osp_present",6144,NULL,4,NULL,0)==pdPASS);
 configASSERT(xTaskCreatePinnedToCore(render_task,"osp_render",12288,NULL,3,NULL,1)==pdPASS);
 ESP_LOGI(TAG,"READY actions=%d render=CPU1 display/touch=CPU0 PSRAM triple canvas DMA double strip",osp_animation_count(player));
}
