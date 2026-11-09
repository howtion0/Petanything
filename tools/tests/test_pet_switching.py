"""Compile the real resource service with SDK/renderer fakes, without a board.

Tests task ownership, slot policy, rollback and upload/button exclusion. These
fakes do NOT validate ESP flash timing, codecs, SHA implementation or graphics;
the existing package and real-runtime smoke tests cover parsing and rendering.
"""
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib

ROOT = Path(__file__).resolve().parents[2]


def package(kind):
    if kind == 1:
        sections = [bytes(64), bytes(2), bytes(1), b'']
        w, h, profile = 1, 1, 2
    elif kind == 2:
        sections = [b'{' + b' ' * 39, b' ' * 10, bytes(2), bytes(1)]
        w, h, profile = 1, 1, 0
    else:
        blob = zlib.compress(bytes(192 * 208 * 3))
        sections = [b''.join(struct.pack('<II', i * len(blob), len(blob)) for i in range(73)), blob * 73, b'', b'']
        w, h, profile = 192, 208, 74
    return struct.pack('<8s9I3f2I32s', b'PETPAK1\0', 1, kind, w, h,
                       *(len(s) for s in sections), profile, 0., 0., .5, 0, 0, bytes(32)) + b''.join(s + bytes(-len(s) % 4) for s in sections)


SDK = r'''
#pragma once
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>
namespace pet { const char* ProcessUpdates(); bool RequestNextModel(); }
using esp_err_t=int;
constexpr int ESP_OK=0, ESP_FAIL=-1, pdTRUE=1, portMAX_DELAY=1000;
constexpr int MALLOC_CAP_SPIRAM=1, MALLOC_CAP_8BIT=2, ESP_PARTITION_MMAP_DATA=0;
constexpr int ESP_PARTITION_TYPE_DATA=0, ESP_PARTITION_SUBTYPE_ANY=0, NVS_READWRITE=1,NVS_READONLY=0;
using portMUX_TYPE=int;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(x) ((void)(x))
#define portEXIT_CRITICAL(x) ((void)(x))
#define ESP_LOGI(...) ((void)0)
#define ESP_LOGE(...) ((void)0)
#define ESP_LOGW(...) ((void)0)
#define pdMS_TO_TICKS(x) (x)
inline void vTaskDelay(int) {}
inline int64_t esp_timer_get_time(){return 100000;}
inline void* heap_caps_malloc(size_t n,int){return malloc(n);}
inline void heap_caps_free(void* p){free(p);}
inline size_t heap_caps_get_free_size(int){return 8000000;}
struct Sem {bool binary=false,signaled=false;};
using SemaphoreHandle_t=Sem*;
inline auto xSemaphoreCreateMutex(){return new Sem;}
inline auto xSemaphoreCreateBinary(){return new Sem{true,false};}
inline int xSemaphoreTake(Sem* s,int){if(s->binary && !s->signaled)pet::ProcessUpdates();assert(!s->binary || s->signaled);return 1;}
inline int xSemaphoreGive(Sem* s){s->signaled=true;return 1;}
inline void vSemaphoreDelete(Sem* s){delete s;}
struct Queue {void* item=nullptr;};using QueueHandle_t=Queue*;
inline auto xQueueCreate(int,size_t){return new Queue;}
inline int xQueueSend(Queue* q,void* p,int){if(q->item)return 0;memcpy(&q->item,p,sizeof(void*));return 1;}
inline int xQueueReceive(Queue* q,void* p,int){if(!q->item)return 0;memcpy(p,&q->item,sizeof(void*));q->item=nullptr;return 1;}
struct esp_partition_t {size_t size=0x300000; std::vector<uint8_t> bytes;int mapped=0;};
inline esp_partition_t partitions[5];
inline bool has_pet2=false;
inline const esp_partition_t* esp_partition_find_first(int,int,const char* n){if(!strcmp(n,"pet2"))return has_pet2?&partitions[4]:nullptr;return &partitions[(n[0]=='b'?2:0)+(n[strlen(n)-1]-'0')];}
inline int esp_partition_read(const esp_partition_t* p,size_t o,void* b,size_t n){if(o+n>p->bytes.size())return -1;memcpy(b,p->bytes.data()+o,n);return 0;}
using esp_partition_mmap_handle_t=esp_partition_t*;
inline int esp_partition_mmap(const esp_partition_t* p,size_t,size_t n,int,const void** b,esp_partition_t** h){if(n>p->bytes.size())return -1;auto* m=const_cast<esp_partition_t*>(p);assert(m->mapped==0);++m->mapped;*h=m;*b=p->bytes.data();return 0;}
inline void esp_partition_munmap(esp_partition_t* p){assert(p->mapped==1);--p->mapped;}
inline int esp_partition_erase_range(const esp_partition_t* p,size_t,size_t){assert(!p->mapped);const_cast<esp_partition_t*>(p)->bytes.clear();return 0;}
inline int esp_partition_write(const esp_partition_t* p,size_t o,const void* b,size_t n){assert(!p->mapped);auto& v=const_cast<esp_partition_t*>(p)->bytes;v.resize(o+n);memcpy(v.data()+o,b,n);return 0;}
struct esp_app_desc_t {uint8_t app_elf_sha256[32]{};};
inline const esp_app_desc_t* esp_app_get_description(){static esp_app_desc_t d;return &d;}
inline void* esp_netif_get_handle_from_ifkey(const char*){return nullptr;}
using nvs_handle_t=int;
inline std::map<std::string,uint8_t> saved,pending;
inline bool fail_commit=false;
inline int nvs_open(const char*,int,int* h){*h=1;return 0;}
inline void nvs_close(int){pending.clear();}
inline int nvs_get_u8(int,const char* k,uint8_t* v){if(!saved.count(k))return -1;*v=saved[k];return 0;}
inline int nvs_set_u8(int,const char* k,uint8_t v){pending[k]=v;return 0;}
inline int nvs_commit(int){if(fail_commit)return -1;for(auto [k,v]:pending)saved[k]=v;return 0;}
inline int nvs_get_str(int,const char*,char*,size_t*){return -1;}
inline int nvs_set_str(int,const char*,const char*){return 0;}
struct Ssid {std::string ssid;};
class SsidManager {public: static SsidManager& GetInstance(){static SsidManager s;return s;}std::vector<Ssid> GetSsidList(){return {};}void AddSsid(const char*,const char*){}void SetDefaultSsid(int){}};
constexpr char kPetOtaToken[]="test",kBackupSsid[]="",kBackupPassword[]="",kBackupFingerprint[]="";
struct mbedtls_sha256_context {};
inline void mbedtls_sha256_init(mbedtls_sha256_context*){}
inline int mbedtls_sha256_starts(mbedtls_sha256_context*,int){return 0;}
inline int mbedtls_sha256_update(mbedtls_sha256_context*,const uint8_t*,size_t){return 0;}
inline int mbedtls_sha256_finish(mbedtls_sha256_context*,uint8_t* d){memset(d,0,32);return 0;}
inline void mbedtls_sha256_free(mbedtls_sha256_context*){}
struct tinfl_decompressor {};
constexpr int TINFL_FLAG_PARSE_ZLIB_HEADER=1,TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF=2,TINFL_STATUS_DONE=0;
inline void tinfl_init(tinfl_decompressor*){}
inline int tinfl_decompress(tinfl_decompressor*,const uint8_t*,size_t*,uint8_t*,uint8_t* out,size_t* n,int){memset(out,0,*n);return 0;}
struct httpd_req_t {const char* uri;size_t content_len;std::vector<uint8_t> body;size_t offset=0;std::string status,response;bool interrupted=false;};
constexpr int HTTPD_RESP_USE_STRLEN=-1,HTTP_GET=0,HTTP_POST=1;
using httpd_handle_t=void*;
struct httpd_config_t {int server_port,ctrl_port,stack_size,max_uri_handlers,recv_wait_timeout,send_wait_timeout;};
#define HTTPD_DEFAULT_CONFIG() httpd_config_t{}
struct httpd_uri_t {const char* uri;int method;int(*handler)(httpd_req_t*);};
inline int httpd_req_get_hdr_value_str(httpd_req_t*,const char*,char* v,size_t){strcpy(v,"test");return 0;}
inline void httpd_resp_set_status(httpd_req_t* r,const char* s){r->status=s;}
inline void httpd_resp_set_type(httpd_req_t*,const char*){}
inline int httpd_resp_send(httpd_req_t* r,const char* b,int){r->response=b;return 0;}
inline int httpd_req_recv(httpd_req_t* r,char* b,size_t n){assert(!pet::RequestNextModel());if(r->interrupted)return -1;n=std::min(n,r->body.size()-r->offset);memcpy(b,r->body.data()+r->offset,n);r->offset+=n;return int(n);}
inline int httpd_start(void**,httpd_config_t*){return 0;}
inline int httpd_stop(void*){return 0;}
inline int httpd_register_uri_handler(void*,httpd_uri_t*){return 0;}
'''

HARNESS = r'''
#include "pet_resources.cc"
#include <fstream>
#include <iterator>
struct AtriRuntime {};
struct osp_player {};
int alive=0; bool fail_live=false,fail_spine=false,fail_render=false;
AtriRuntime* atri_runtime_create_assets(const AtriAssets*,const uint16_t*){if(fail_live)return nullptr;assert(alive++==0);return new AtriRuntime;}
void atri_runtime_destroy(AtriRuntime* p){if(p){--alive;delete p;}}
void atri_runtime_default_background(uint16_t* p){std::fill(p,p+224*184,123);}
void atri_runtime_set_background(AtriRuntime*,const uint16_t*){}
bool atri_runtime_render(AtriRuntime*,uint16_t*,const AtriInput*,bool,float){return !fail_render;}
void osp_set_allocator(void*(*)(size_t),void(*)(void*)){}
osp_player* osp_create(const osp_asset*){if(fail_spine)return nullptr;assert(alive++==0);return new osp_player;}
void osp_destroy(osp_player* p){if(p){--alive;delete p;}}
int osp_animation_count(const osp_player*){return 1;}
const char* osp_animation_name(const osp_player*,int){return "wait";}
float osp_animation_duration(const osp_player*,int){return 1;}
int osp_play(osp_player*,int,int){return 1;}
void osp_update(osp_player*,float){}
void osp_render_over(osp_player*,uint16_t*,int,int,float,float,float){}
std::vector<uint8_t> read(const char* name){std::ifstream f(name,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
void click(unsigned kind){assert(pet::RequestNextModel());assert(!pet::RequestNextModel());assert(pet::ProcessUpdates());assert(pet::current_kind==kind);assert(pet::background[0]==123);}
int main(int argc,char** argv) {
    assert(argc==3);
    using namespace pet;
    auto live=read(argv[1]), picture=read(argv[2]);
    partitions[0].bytes=live;partitions[1].bytes=picture;
    assert(!RequestNextModel());assert(Initialize());assert(current_kind==Live2D);
    for(int i=0;i<10;++i){click(Spine);assert(builtin_active);click(Picture);click(Live2D);}
    // Successful selection persists across initialization; no resource rewritten.
    click(Spine);Shutdown();assert(alive==0);assert(Initialize());assert(current_kind==Spine && builtin_active);
    click(Picture);Shutdown();assert(Initialize());assert(current_kind==Picture && !builtin_active);
    // Commit and load failures restore the selected picture, including buffers.
    fail_commit=true;auto count=switches;assert(!Activate(0));assert(current_kind==Picture && switches==count);fail_commit=false;
    fail_live=true;assert(!Activate(0));assert(current_kind==Picture && model->frame);fail_live=false;
    fail_render=true;assert(!Activate(0));assert(current_kind==Picture && model->frame);fail_render=false;
    assert(Activate(kBuiltinSpine));
    fail_live=true;assert(!Activate(0));assert(builtin_active && model->spine);fail_live=false;
    // Button reservation rejects uploads before erase. HTTP reservation rejects
    // every button attempt during recv AND keeps it until render-task completion.
    assert(RequestNextModel());httpd_req_t blocked{"/pet/model",live.size(),live};Upload(&blocked);assert(blocked.status=="409 Conflict");ProcessUpdates();
    assert(Activate(kBuiltinSpine));
    auto preserved=partitions[1].bytes;
    httpd_req_t upload{"/pet/model",live.size(),live};Upload(&upload);
    assert(upload.status=="200 OK" && current_kind==Live2D && pet_slot==0);
    assert(partitions[1].bytes==preserved);
    httpd_req_t cut{"/pet/model",picture.size(),picture};cut.interrupted=true;assert(Upload(&cut)==ESP_FAIL);
    assert(RequestNextModel());ProcessUpdates(); // early return released reservation
    // Partial/bad inactive resources are skipped; embedded Spine is still usable.
    assert(Activate(0));partitions[1].bytes.clear();click(Spine);click(Live2D);
    partitions[1].bytes=picture;partitions[1].bytes[64]=1; // digest rejected by Mapping
    click(Spine);click(Live2D);
    // A total reload failure exposes recovery state, never a stale model digest.
    assert(Activate(kBuiltinSpine));fail_live=fail_spine=true;
    assert(!Activate(0));assert(!model && current_kind==0 && pet_digest[0]==0);
    fail_live=fail_spine=false;click(Live2D);
    // Optional third flash slot: same-kind Live2D models must both be reachable.
    partitions[1].bytes=picture;partitions[4].bytes=live;has_pet2=true;
    Header second{};memcpy(&second,partitions[4].bytes.data(),sizeof(second));second.profile=2;
    memcpy(partitions[4].bytes.data(),&second,sizeof(second));
    for(int i=0;i<10;++i){
        click(Live2D);assert(pet_slot==2 && current_profile==2 && saved["pet_source"]==3);
        click(Spine);assert(builtin_active && saved["pet_source"]==2);
        click(Picture);assert(pet_slot==1);click(Live2D);assert(pet_slot==0);
    }
    click(Live2D);Shutdown();assert(Initialize());assert(pet_slot==2 && current_profile==2 && !builtin_active);
    fail_commit=true;assert(!Activate(0));assert(pet_slot==2 && current_profile==2);fail_commit=false;
    // Oversize packets cannot erase a smaller physical partition.
    auto untouched=partitions[0].bytes;
    partitions[0].size=96;httpd_req_t too_big{"/pet/model",live.size(),live};Upload(&too_big);
    assert(too_big.status=="413 Payload Too Large" && partitions[0].bytes==untouched);partitions[0].size=0x200000;
    // Corrupt same-kind candidate is skipped, then the same old cycle remains.
    assert(Activate(0));partitions[4].bytes[64]=1;click(Spine);click(Picture);click(Live2D);
    // A persisted optional source cannot become an out-of-bounds partition lookup.
    Shutdown();has_pet2=false;saved["pet_slot"]=2;saved["pet_source"]=3;
    assert(Initialize());assert(current_kind==Live2D && pet_slot==0);
    Shutdown();assert(alive==0);for(auto& p:partitions)assert(p.mapped==0);
}
'''


TRIO_HARNESS = HARNESS.split('int main(')[0] + r"""
int main(int argc,char** argv) {
    assert(argc==4);using namespace pet;
    auto live=read(argv[1]),spine=read(argv[3]),atri=read(argv[2]);
    Header h{};memcpy(&h,atri.data(),sizeof(h));h.profile=2;memcpy(atri.data(),&h,sizeof(h));
    has_pet2=true;partitions[0].bytes=live;partitions[1].bytes=atri;partitions[4].bytes=spine;
    saved["pet_slot"]=0;saved["pet_source"]=2; // old builtin selection must migrate safely
    assert(Initialize());assert(current_kind==Live2D && pet_slot==0 && !kHasBuiltinSpine);
    for(int i=0;i<10;++i){
        click(Live2D);assert(pet_slot==1 && current_profile==2);
        click(Spine);assert(pet_slot==2 && !builtin_active && saved["pet_source"]==3);
        click(Live2D);assert(pet_slot==0 && current_profile==3);
    }
    auto old_live=partitions[0].bytes,old_atri=partitions[1].bytes,old_spine=partitions[4].bytes;
    httpd_req_t active{"/pet/model",live.size(),live};Upload(&active);
    assert(active.status=="409 Conflict" && partitions[0].bytes==old_live && partitions[1].bytes==old_atri);
    click(Live2D);httpd_req_t inactive{"/pet/model",live.size(),live};Upload(&inactive);
    assert(inactive.status=="200 OK" && pet_slot==0);
    assert(partitions[1].bytes==old_atri && partitions[4].bytes==old_spine);
    httpd_req_t other{"/pet/model",spine.size(),spine};Upload(&other);assert(other.status=="200 OK" && pet_slot==2);
    Shutdown();assert(Initialize());assert(current_kind==Spine && pet_slot==2 && !builtin_active);
    click(Live2D);partitions[4].bytes[64]=1;
    click(Live2D);click(Live2D);assert(pet_slot==0); // bad Spine skipped, no hidden builtin
    assert(!Activate(kBuiltinSpine));
    Shutdown();partitions[0].bytes.clear();saved["pet_slot"]=0;saved["pet_source"]=0;
    assert(Initialize());assert(current_kind==0 && !model);
    httpd_req_t recovery{"/pet/model",live.size(),live};Upload(&recovery);
    assert(recovery.status=="200 OK" && pet_slot==0 && current_profile==3);
    Shutdown();assert(alive==0);for(auto& p:partitions)assert(p.mapped==0);
}
"""


class PetSwitchTests(unittest.TestCase):
    def test_service_lifecycle_failures_and_upload_exclusion(self):
        self.run_service(True,HARNESS)

    def test_trio_without_builtin_persistence_and_targeted_ota(self):
        self.run_service(False,TRIO_HARNESS)

    def run_service(self,builtin,harness):
        with tempfile.TemporaryDirectory() as folder:
            tmp = Path(folder)
            (tmp/'sdk.h').write_text(SDK)
            for name in ['esp_partition.h','esp_app_desc.h','esp_netif.h','esp_heap_caps.h',
                         'esp_http_server.h','esp_log.h','esp_timer.h','nvs.h','ssid_manager.h','sdkconfig.h',
                         'pet_private.h','mbedtls/sha256.h','miniz.h','freertos/FreeRTOS.h',
                         'freertos/semphr.h','freertos/queue.h']:
                path = tmp/name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text('#include "sdk.h"\n')
            # Production embed labels are supplied by a tiny assembler fixture.
            (tmp/'spine.pet').write_bytes(package(2))
            (tmp/'live.pet').write_bytes(package(1))
            (tmp/'picture.pet').write_bytes(package(3))
            if not builtin:
                dual=bytearray(package(1))
                struct.pack_into('<I',dual,36,11)  # second texture: dimensions + RGB565/A8
                struct.pack_into('<I',dual,40,3)
                dual.extend(struct.pack('<II',1,1)+bytes(4))
                (tmp/'live.pet').write_bytes(dual)
                (tmp/'picture.pet').write_bytes(package(1))  # ATRI profile 2 in trio harness

            section = '.section __TEXT,__const' if sys.platform == 'darwin' else '.section .rodata'
            (tmp/'asset.S').write_text(section+'\n.globl _binary_builtin_spine_pet_start\n_binary_builtin_spine_pet_start:\n.incbin "'+str(tmp/'spine.pet')+'"\n.globl _binary_builtin_spine_pet_end\n_binary_builtin_spine_pet_end:\n')
            (tmp/'test.cc').write_text(harness)
            exe = tmp/'test'
            subprocess.run(['cc','-std=c11','-fsanitize=address,undefined','-c',
                            str(ROOT/'core/picture/pet_model.c'),'-o',str(tmp/'pet_model.o')],check=True)
            subprocess.run(['c++','-std=c++17',f'-DCONFIG_PET_BUILTIN_SPINE={int(builtin)}','-g','-fsanitize=address,undefined',
                            '-I',str(tmp),'-I',str(ROOT/'ports/esp-bsp/pet_assets'),
                            '-I',str(ROOT/'ports/esp-bsp/pet_assets/include'),
                            '-I',str(ROOT/'core/picture'),'-I',str(ROOT/'core/spine/include'),
                            '-I',str(ROOT/'projects/esp32/xiaozhi-live2d/live2d_components/atri_runtime/include'),
                            str(tmp/'test.cc'),*([str(tmp/'asset.S')] if builtin else []),str(tmp/'pet_model.o'),
                            '-o',str(exe)],check=True)
            subprocess.run([str(exe),str(tmp/'live.pet'),str(tmp/'picture.pet'),*([str(tmp/'spine.pet')] if not builtin else [])],check=True,timeout=30)


if __name__ == '__main__': unittest.main()
