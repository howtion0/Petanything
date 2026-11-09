#include "atri_runtime.h"

#include <assert.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_heap_caps.h"

static int64_t now_us = 10000000;
static unsigned allocations;
static unsigned attempts;
static unsigned fail_attempt;
static unsigned tap_actions;

int64_t esp_timer_get_time(void) { return now_us; }

void test_log(const char* tag, const char* format, ...) {
    (void)tag;
    char message[256];
    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    if (strstr(message, "tap action ")) {
        ++tap_actions;
    }
}

static bool allow_allocation(uint32_t caps) {
    assert(caps == (MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    ++attempts;
    return attempts != fail_attempt;
}

void* heap_caps_malloc(size_t size, uint32_t caps) {
    if (!allow_allocation(caps)) {
        return NULL;
    }
    void* ptr = malloc(size);
    allocations += ptr != NULL;
    return ptr;
}

void* heap_caps_calloc(size_t count, size_t size, uint32_t caps) {
    if (!allow_allocation(caps)) {
        return NULL;
    }
    void* ptr = calloc(count, size);
    allocations += ptr != NULL;
    return ptr;
}

void* heap_caps_aligned_alloc(size_t alignment, size_t size, uint32_t caps) {
    if (!allow_allocation(caps)) {
        return NULL;
    }
    if (alignment < sizeof(void*)) {
        alignment = sizeof(void*);
    }
    void* ptr = NULL;
    if (posix_memalign(&ptr, alignment, size) != 0) {
        return NULL;
    }
    ++allocations;
    return ptr;
}

void heap_caps_free(void* ptr) {
    if (ptr) {
        assert(allocations > 0);
        --allocations;
        free(ptr);
    }
}

static size_t changed_pixels(const uint16_t* first, const uint16_t* second) {
    size_t count = 0;
    for (size_t i = 0; i < ATRI_FRAME_PIXELS; ++i) {
        count += first[i] != second[i];
    }
    return count;
}


static uint32_t word(const unsigned char* p){uint32_t v;memcpy(&v,p,4);return v;}
int main(void) {
    const char* path=getenv("PET_TEST_PACKAGE");assert(path);
    FILE* file=fopen(path,"rb");assert(file);fseek(file,0,SEEK_END);long length=ftell(file);rewind(file);
    unsigned char* bytes=malloc(length);assert(fread(bytes,1,length,file)==(size_t)length);fclose(file);
    assert(length>96 && !memcmp(bytes,"PETPAK1",7) && word(bytes+12)==1);
    uint32_t sizes[4];const unsigned char* parts[4];size_t offset=96;
    for(int i=0;i<4;++i){sizes[i]=word(bytes+24+i*4);parts[i]=bytes+offset;offset+=(sizes[i]+3)&~3u;}assert(offset==(size_t)length);
    AtriAssets a={0};a.moc=parts[0];a.moc_size=sizes[0];a.rgb565=(const uint16_t*)parts[1];a.a8=parts[2];a.texture_width=word(bytes+16);a.texture_height=word(bytes+20);a.klee_motions=word(bytes+40)==1;
    if(sizes[3]){a.second_width=word(parts[3]);a.second_height=word(parts[3]+4);a.rgb565_second=(const uint16_t*)(parts[3]+8);a.a8_second=parts[3]+8+a.second_width*a.second_height*2;}
    uint16_t* frame=malloc(ATRI_FRAME_PIXELS*2);uint16_t* reference=malloc(ATRI_FRAME_PIXELS*2);
    uint16_t* bg=malloc(ATRI_RENDER_WIDTH*ATRI_RENDER_HEIGHT*2);atri_runtime_default_background(bg);
    AtriRuntime* runtime=atri_runtime_create_assets(&a,bg);
    if(getenv("PET_EXPECT_REJECT")){assert(!runtime);assert(allocations==0);free(bg);free(reference);free(frame);free(bytes);puts("invalid MOC rejected with no leaked allocations");return 0;}
    assert(runtime);
    AtriInput input={0};assert(atri_runtime_render(runtime,frame,&input,false,0));memcpy(reference,frame,ATRI_FRAME_PIXELS*2);
    const char* preview=getenv("PET_TEST_PREVIEW");if(preview){FILE* f=fopen(preview,"wb");assert(f);fprintf(f,"P6\n448 368\n255\n");for(size_t i=0;i<ATRI_FRAME_PIXELS;++i){uint16_t v=frame[i];fputc(((v>>11)&31)*255/31,f);fputc(((v>>5)&63)*255/63,f);fputc((v&31)*255/31,f);}fclose(f);}
    input.touch=(AtriTouchState){true,370,120};for(int i=0;i<12;++i){now_us+=100000;assert(atri_runtime_render(runtime,frame,&input,true,0.7f));}
    assert(changed_pixels(reference,frame)>100);
    memset(bg,0,ATRI_RENDER_WIDTH*ATRI_RENDER_HEIGHT*2);atri_runtime_set_background(runtime,bg);assert(atri_runtime_render(runtime,frame,NULL,false,0));assert(changed_pixels(reference,frame)>1000);
    atri_runtime_destroy(runtime);assert(allocations==0);
    free(bg);free(reference);free(frame);free(bytes);puts("external assets, touch/dialogue, background and cleanup passed");
    return 0;
}
