#include "spine_widget.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef SL_USE_SDL
#include <SDL.h>
#endif
#define WIDTH 480
#define HEIGHT 480
static uint32_t framebuffer[WIDTH*HEIGHT];
static uint32_t draw_buffer[WIDTH*HEIGHT];
static void flush(lv_display_t *display,const lv_area_t *area,uint8_t *data){
    int width=lv_area_get_width(area);
    for(int y=area->y1;y<=area->y2;y++) memcpy(framebuffer+y*WIDTH+area->x1,data+(y-area->y1)*width*4,width*4);
    lv_display_flush_ready(display);
}
static int save_frame(const char *path){
    FILE *f=fopen(path,"wb");if(!f){perror(path);return 0;}
    fprintf(f,"P6\n%d %d\n255\n",WIDTH,HEIGHT);
    for(int i=0;i<WIDTH*HEIGHT;i++){unsigned char rgb[3]={(unsigned char)(framebuffer[i]>>16),(unsigned char)(framebuffer[i]>>8),(unsigned char)framebuffer[i]};fwrite(rgb,1,3,f);}
    return fclose(f)==0;
}
int main(int argc,char **argv){
    if(argc<5){fprintf(stderr,"Usage: %s atlas skeleton animation output-prefix [scale x y] [--window]\n",argv[0]);return 2;}
    int windowed=strcmp(argv[argc-1],"--window")==0;
#ifndef SL_USE_SDL
    if(windowed){fprintf(stderr,"Build with -DSL_USE_SDL=ON for a desktop window.\n");return 2;}
#endif
    lv_init();lv_display_t *display=lv_display_create(WIDTH,HEIGHT);
    lv_display_set_color_format(display,LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_buffers(display,draw_buffer,NULL,sizeof(draw_buffer),LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(display,flush);
    /* Each showcase segment starts from a fresh setup pose. */
    const char *actions[]={"wait","move","attack","reload","s","victory","victoryloop","die"};
    const char *labels[]={"待机","移动","攻击","换弹","特殊动作（s）","胜利","胜利循环","倒下"};
    const unsigned lengths[]={240,216,180,240,240,480,240,180};
    int showcase=getenv("SL_SHOWCASE_YURINE")!=NULL, action=0;
    unsigned segment_frame=0;
    char error[512];sl_player *p=sl_create(lv_screen_active(),WIDTH,HEIGHT,argv[1],argv[2],showcase?actions[0]:argv[3],error,sizeof(error));
    if(!p){fprintf(stderr,"%s\n",error);lv_deinit();return 1;}
    const char *skin=getenv("SL_SKIN");
    if(skin && !sl_set_skin(p,skin)){fprintf(stderr,"Skin not found: %s\n",skin);sl_destroy(p);lv_deinit();return 1;}
    int numeric_argc=argc-windowed;
    sl_transform(p,numeric_argc>6?strtof(argv[6],NULL):240,numeric_argc>7?strtof(argv[7],NULL):430,numeric_argc>5?strtof(argv[5],NULL):.55f);
#ifdef SL_USE_SDL
    SDL_Window *window=NULL;SDL_Renderer *renderer=NULL;SDL_Texture *texture=NULL;
    if(windowed){
        if(SDL_Init(SDL_INIT_VIDEO)!=0){fprintf(stderr,"%s\n",SDL_GetError());sl_destroy(p);lv_deinit();return 1;}
        window=SDL_CreateWindow("Spine + LVGL | C/C++",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,WIDTH,HEIGHT,0);
        renderer=window?SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE):NULL;
        texture=renderer?SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,WIDTH,HEIGHT):NULL;
        if(!texture){fprintf(stderr,"%s\n",SDL_GetError());SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();sl_destroy(p);lv_deinit();return 1;}
    }
#endif
    int running=1,success=1;unsigned frame=0;
    while(running&&(windowed||frame<(showcase?2016:120))){
        if(showcase && segment_frame==0){
            char title[256];snprintf(title,sizeof(title),"花园百合铃 | %d/8 %s [%s]",action+1,labels[action],actions[action]);
            puts(title);fflush(stdout);
#ifdef SL_USE_SDL
            if(window)SDL_SetWindowTitle(window,title);
#endif
        }
        sl_update(p,1.0f/60);lv_tick_inc(17);lv_refr_now(display);
        if((getenv("SL_CAPTURE_ALL") && frame%3==0)||frame==0||frame==30||frame==60||frame==119){char path[1024];snprintf(path,sizeof(path),"%s-%03u.ppm",argv[4],frame);if(!save_frame(path)){success=0;break;}}
#ifdef SL_USE_SDL
        if(windowed){SDL_Event e;while(SDL_PollEvent(&e))if(e.type==SDL_QUIT)running=0;SDL_UpdateTexture(texture,NULL,framebuffer,WIDTH*4);SDL_RenderCopy(renderer,texture,NULL,NULL);SDL_RenderPresent(renderer);SDL_Delay(16);}
#endif
        frame++;
        if(showcase && ++segment_frame>=lengths[action]){
            if(++action==8){
                puts("All 8 animations demonstrated.");fflush(stdout);
                showcase=0;
                if(!windowed)break;
                action=0;
#ifdef SL_USE_SDL
                if(window)SDL_SetWindowTitle(window,"花园百合铃 | 全部动作演示完成 · 待机");
#endif
            }
            sl_destroy(p);
            p=sl_create(lv_screen_active(),WIDTH,HEIGHT,argv[1],argv[2],actions[action],error,sizeof(error));
            if(!p){fprintf(stderr,"%s\n",error);success=0;break;}
            sl_transform(p,numeric_argc>6?strtof(argv[6],NULL):240,numeric_argc>7?strtof(argv[7],NULL):430,numeric_argc>5?strtof(argv[5],NULL):.55f);
            segment_frame=0;
        }
    }
#ifdef SL_USE_SDL
    SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);if(windowed)SDL_Quit();
#endif
    sl_destroy(p);lv_deinit();printf("Rendered %u frames through LVGL (%dx%d).\n",frame,WIDTH,HEIGHT);return success?0:1;
}
