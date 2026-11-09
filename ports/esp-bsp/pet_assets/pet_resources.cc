#include "pet_resources.h"
#include "pet_package.h"
#include "pet_selection.h"
#include "picture_tilt.h"
#include "pet_compositor.h"
#include "pet_drag.h"
#include "pet_private.h"
#include "pet_model.h"
#include "openspine/openspine.h"
#include "esp_partition.h"
#include "esp_app_desc.h"
#include "esp_netif.h"
#include "esp_heap_caps.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "nvs.h"
#include "ssid_manager.h"
#include "mbedtls/sha256.h"
#include "miniz.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/queue.h"
#include <algorithm>
#include <memory>
#include <cstdio>
#include <cstring>
#include "sdkconfig.h"

namespace pet {
#if CONFIG_PET_BUILTIN_SPINE
extern const uint8_t builtin_spine_start[] asm("_binary_builtin_spine_pet_start");
extern const uint8_t builtin_spine_end[] asm("_binary_builtin_spine_pet_end");
constexpr bool kHasBuiltinSpine=true;
#else
constexpr bool kHasBuiltinSpine=false;
#endif
namespace {
constexpr char kTag[]="PetResources";
constexpr size_t kPixels=224*184, kFrameBytes=192*208*3;
portMUX_TYPE tilt_mux=portMUX_INITIALIZER_UNLOCKED;
TiltSample latest_tilt;
TiltSample ReadTilt() {
    portENTER_CRITICAL(&tilt_mux);auto value=latest_tilt;portEXIT_CRITICAL(&tilt_mux);
    if(esp_timer_get_time()-value.time_us>200000)value.available=false;
    return value;
}
void* Psram(size_t bytes) {return heap_caps_malloc(bytes,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);}

struct Mapping {
    esp_partition_mmap_handle_t handle=0;
    bool mapped=false;
    Package package;
    Mapping()=default;
    Mapping(const Mapping&)=delete;
    Mapping& operator=(const Mapping&)=delete;
    Mapping& operator=(Mapping&& other) noexcept {
        if(this!=&other){
            if(mapped)esp_partition_munmap(handle);
            handle=other.handle;mapped=other.mapped;package=other.package;
            other.mapped=false;other.handle=0;other.package={};
        }
        return *this;
    }
    ~Mapping(){if(mapped)esp_partition_munmap(handle);}
    bool Builtin() {
#if CONFIG_PET_BUILTIN_SPINE
        return BindSections(builtin_spine_start,size_t(builtin_spine_end-builtin_spine_start),package) &&
            package.header.kind==Spine;
#else
        return false;
#endif
    }
    bool Load(const esp_partition_t* partition) {
        Header header{};
        if(!partition || esp_partition_read(partition,0,&header,sizeof(header))!=ESP_OK ||
           !ParseHeader(&header,sizeof(header),package) || package.total>partition->size) return false;
        const void* bytes=nullptr;
        if(esp_partition_mmap(partition,0,package.total,ESP_PARTITION_MMAP_DATA,&bytes,&handle)!=ESP_OK) return false;
        mapped=true;
        if(!BindSections(bytes,package.total,package)) return false;
        mbedtls_sha256_context sha;mbedtls_sha256_init(&sha);
        bool ok=mbedtls_sha256_starts(&sha,0)==0 && mbedtls_sha256_update(&sha,static_cast<const uint8_t*>(bytes),64)==0;
        for(size_t offset=96;ok && offset<package.total;offset+=16384) {
            ok=mbedtls_sha256_update(&sha,static_cast<const uint8_t*>(bytes)+offset,std::min(size_t(16384),package.total-offset))==0;
            vTaskDelay(1);
        }
        uint8_t digest[32];ok=ok && mbedtls_sha256_finish(&sha,digest)==0;
        mbedtls_sha256_free(&sha);
        return ok && !std::memcmp(digest,package.header.digest,32);
    }
};

struct Model {
    Mapping source;
    AtriRuntime* live=nullptr;
    osp_player* spine=nullptr;
    uint8_t* frame=nullptr;
    tinfl_decompressor* inflater=nullptr;
    int cached_frame=-1;
    pet_row_t row=PET_ROW_BOOT_WELCOME;
    int local_frame=0,tap_index=0;
    int64_t next_frame=0,previous_time=0,action_started=0;
    int wait_action=0,action=0,next_action=0;
    bool touched=false;
    picture::Drag drag;
    bool tilt_owned=false,tilt_suppressed=false;
    float tilt_offset=0;
    ~Model(){atri_runtime_destroy(live);osp_destroy(spine);heap_caps_free(frame);heap_caps_free(inflater);}
    bool DecodeFrame(int index) {
        if(index<0 || index>=73 || !frame || !inflater) return false;
        if(index==cached_frame) return true;
        const auto& p=source.package;
        uint32_t offset,length;std::memcpy(&offset,p.data[0]+index*8,4);std::memcpy(&length,p.data[0]+index*8+4,4);
        size_t consumed=length,produced=kFrameBytes;
        tinfl_init(inflater);
        auto result=tinfl_decompress(inflater,p.data[1]+offset,&consumed,frame,frame,&produced,
            TINFL_FLAG_PARSE_ZLIB_HEADER|TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
        if(result!=TINFL_STATUS_DONE || consumed!=length || produced!=kFrameBytes) return false;
        cached_frame=index;return true;
    }
    bool Load(const esp_partition_t* partition,const uint16_t* background) {
        if(!source.Load(partition))return false;
        return Create(background);
    }
    bool Create(const uint16_t* background) {
        const auto& p=source.package;const auto& h=p.header;
        if(h.kind==Live2D) {
            AtriAssets assets{};
            assets.moc=p.data[0];assets.moc_size=h.sizes[0];assets.rgb565=reinterpret_cast<const uint16_t*>(p.data[1]);assets.a8=p.data[2];
            assets.texture_width=h.width;assets.texture_height=h.height;assets.klee_motions=h.profile==1;
            if(h.profile==3) {
                std::memcpy(&assets.second_width,p.data[3],4);std::memcpy(&assets.second_height,p.data[3]+4,4);
                assets.rgb565_second=reinterpret_cast<const uint16_t*>(p.data[3]+8);
                assets.a8_second=p.data[3]+8+assets.second_width*assets.second_height*2;
            }
            live=atri_runtime_create_assets(&assets,background);
            return live!=nullptr;
        }
        if(h.kind==Spine) {
            osp_asset asset{p.data[0],h.sizes[0],reinterpret_cast<const char*>(p.data[1]),h.sizes[1],
                {reinterpret_cast<const uint16_t*>(p.data[2]),p.data[3],int(h.width),int(h.height)}};
            spine=osp_create(&asset);
            if(!spine || osp_animation_count(spine)<1)return false;
            for(int i=0;i<osp_animation_count(spine);++i)if(!std::strcmp(osp_animation_name(spine,i),"wait"))wait_action=i;
            action=wait_action;next_action=(wait_action+1)%osp_animation_count(spine);
            return osp_play(spine,wait_action,1)!=0;
        }
        if(h.kind==Picture) {
            drag.Reset(h.profile==74?picture::Fit(192,208,224,184,h.x,h.y,h.scale):
                picture::Fit(192,208,224,184,112,184,0.8f));
            frame=static_cast<uint8_t*>(Psram(kFrameBytes));inflater=static_cast<tinfl_decompressor*>(Psram(sizeof(tinfl_decompressor)));
            if(!frame || !inflater)return false;
            // Validate every compressed frame before committing this slot.
            for(int i=0;i<73;++i){if(!DecodeFrame(i))return false;vTaskDelay(1);}
            return DecodeFrame(0);
        }
        return false;
    }
    void SetRow(pet_row_t next,int64_t now) {row=next;local_frame=0;next_frame=now+int64_t(pet_row_frame_duration_ms(row,0))*1000;}
    bool Render(uint16_t* full,uint16_t* small,const uint16_t* background,const AtriInput* input,bool dialogue,float mouth) {
        if(live)return atri_runtime_render(live,full,input,dialogue,mouth);
        const auto& h=source.package.header;
        const int64_t now=esp_timer_get_time();
        const bool pressed=input && input->touch.pressed;
        std::memcpy(small,background,kPixels*2);
        if(spine) {
            float delta=previous_time ? float(now-previous_time)/1000000.f:0;previous_time=now;
            if(pressed && !touched) {
                action=next_action;next_action=(next_action+1)%osp_animation_count(spine);action_started=now;
                osp_play(spine,action,action==wait_action);delta=0;
            }
            if(action!=wait_action && float(now-action_started)/1000000.f>=osp_animation_duration(spine,action)) {
                action=wait_action;osp_play(spine,action,1);delta=0;
            }
            osp_update(spine,std::min(delta,0.25f));
            osp_render_over(spine,small,224,184,h.x,h.y,h.scale);
        } else if(frame) {
            const auto tilt=ReadTilt();
            if(!tilt.available || !tilt.active)tilt_suppressed=false;
            if(pressed || dialogue)tilt_suppressed=true;
            if(!next_frame)SetRow(PET_ROW_BOOT_WELCOME,now);
            auto displayed=drag.Position();
            displayed.x=std::clamp(displayed.x+int(std::lround(tilt_offset)),0,224-displayed.width);
            const auto gesture=drag.Update(pressed,input?input->touch.x/2:0,input?input->touch.y/2:0,
                now,dialogue,displayed,224,184);
            if(pressed || dialogue){tilt_offset=0;tilt_owned=false;}
            if(gesture.jump_started)SetRow(PET_ROW_LONG_PRESS_JUMP,now);
            if(gesture.drag_started){SetRow(PET_ROW_IDLE,now);ESP_LOGI(kTag,"picture drag begin");}
            if(drag.Dragging() && gesture.dx) {
                const auto target=gesture.dx>0?PET_ROW_DRAG_RIGHT:PET_ROW_DRAG_LEFT;
                if(row!=target)SetRow(target,now);
            }
            if(gesture.tap){const pet_row_t rows[]={PET_ROW_TAP_FAILED,PET_ROW_TAP_WAITING,PET_ROW_TAP_REVIEW};SetRow(rows[tap_index++%3],now);}
            if(gesture.released && !drag.Jumping())SetRow(PET_ROW_IDLE,now);
            unsigned steps=0;
            while(now>=next_frame && ++steps<74) {
                if(++local_frame>=pet_row_frame_count(row)){local_frame=0;if(row!=PET_ROW_IDLE && !drag.Jumping())row=PET_ROW_IDLE;}
                next_frame+=int64_t(pet_row_frame_duration_ms(row,local_frame))*1000;
            }
            const bool may_tilt=!dialogue && !pressed && !touched && !tilt_suppressed &&
                tilt.available && tilt.calibrated && (row==PET_ROW_IDLE || tilt_owned);
            if(may_tilt && tilt.active) {
                const auto target=tilt.horizontal_deg>=0?PET_ROW_DRAG_RIGHT:PET_ROW_DRAG_LEFT;
                if(!tilt_owned || row!=target)SetRow(target,now);
                tilt_owned=true;tilt_offset=tilt.offset_px;
            } else if(tilt_owned) {
                tilt_owned=false;
                if(!pressed && !touched)SetRow(PET_ROW_IDLE,now);
            }
            if(!tilt_owned)tilt_offset*=0.75f;
            if(!DecodeFrame(pet_row_global_frame(row,local_frame)))return false;
            auto rect=drag.Position();
            rect.x=std::clamp(rect.x+int(std::lround(tilt_offset)),0,224-rect.width);
            if(!picture::Composite(reinterpret_cast<const uint16_t*>(frame),frame+192*208*2,
                192*208,192,208,small,kPixels,224,184,rect))return false;
        } else return false;
        touched=pressed;
        for(int y=0;y<184;++y)for(int x=0;x<224;++x){auto v=small[y*224+x];size_t pos=size_t(y*2)*448+x*2;full[pos]=full[pos+1]=full[pos+448]=full[pos+449]=v;}
        return true;
    }
};

struct Update {int slot;bool background;bool ok=false;SemaphoreHandle_t done;bool cycle=false;};
std::unique_ptr<Model> model;
uint16_t* background=nullptr;
uint16_t* small=nullptr;
uint16_t* probe=nullptr;
QueueHandle_t updates=nullptr;
SemaphoreHandle_t status_mutex=nullptr;
httpd_handle_t server=nullptr;
bool ready=false;
std::atomic<bool> button_ready{false};
ResourceOperation operation;
Update button_request{-1,false,false,nullptr,true};
int pet_slot=0,bg_slot=0;
bool builtin_active=false;
uint32_t current_kind=0,current_profile=0;
char pet_digest[65]{},bg_digest[65]{},firmware_digest[65]{};
unsigned switches=0,background_updates=0;
const esp_partition_t* Find(bool bg,int slot){
    const char* pets[]={"pet0","pet1","pet2"};const char* backgrounds[]={"bg0","bg1"};
    if(slot<0 || slot>=(bg?2:kModelSlots))return nullptr;
    return esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_ANY,bg?backgrounds[slot]:pets[slot]);
}
void Hex(char* out,const uint8_t* bytes){for(int i=0;i<32;++i)std::snprintf(out+i*2,3,"%02x",bytes[i]);}
bool SaveSlot(bool bg,int slot) {
    nvs_handle_t nvs;auto err=nvs_open("pet_resources",NVS_READWRITE,&nvs);if(err!=ESP_OK)return false;
    if(bg)err=nvs_set_u8(nvs,"bg_slot",uint8_t(slot));
    else {
        // Store one selection value atomically. Preserve pet_slot for old firmware
        // and as the upload fallback while the embedded model is selected.
        if(slot!=kBuiltinSpine)err=nvs_set_u8(nvs,"pet_slot",uint8_t(SlotForSource(slot)));
        if(err==ESP_OK)err=nvs_set_u8(nvs,"pet_source",uint8_t(slot));
    }
    if(err==ESP_OK)err=nvs_commit(nvs);
    nvs_close(nvs);
    return err==ESP_OK;
}
int ReadSlot(bool bg) {
    nvs_handle_t nvs;uint8_t slot=0;
    if(nvs_open("pet_resources",NVS_READONLY,&nvs)==ESP_OK){nvs_get_u8(nvs,bg?"bg_slot":"pet_slot",&slot);nvs_close(nvs);}
    return slot<(bg?2:kModelSlots) && Find(bg,slot)?slot:0;
}
int ReadSource() {
    nvs_handle_t nvs;uint8_t source=uint8_t(SourceForSlot(pet_slot));
    if(nvs_open("pet_resources",NVS_READONLY,&nvs)==ESP_OK){nvs_get_u8(nvs,"pet_source",&source);nvs_close(nvs);}
    return (source==kBuiltinSpine && kHasBuiltinSpine) || (source!=kBuiltinSpine && source<=kModelSlots && Find(false,SlotForSource(source)))?source:SourceForSlot(pet_slot);
}
uint32_t SlotKind(int slot) {
    const auto* partition=Find(false,slot);Header header{};Package p;
    return partition && esp_partition_read(partition,0,&header,sizeof(header))==ESP_OK &&
        ParseHeader(&header,sizeof(header),p) && p.total<=partition->size && header.kind!=Background ? header.kind:0;
}
ModelSlotInfo SlotInfo(int slot) {
    const auto* partition=Find(false,slot);Header header{};Package p;
    if(!partition)return {};
    if(esp_partition_read(partition,0,&header,sizeof(header))==ESP_OK &&
       ParseHeader(&header,sizeof(header),p) && p.total<=partition->size && header.kind!=Background)
        return {header.kind,header.profile,partition->size};
    return {0,0,partition->size};
}
bool LoadSource(Model& value,int source) {
    return source==kBuiltinSpine ? value.source.Builtin() && value.Create(background) :
        value.Load(Find(false,SlotForSource(source)),background);
}
void RecordModel(int source) {
    xSemaphoreTake(status_mutex,portMAX_DELAY);
    builtin_active=source==kBuiltinSpine;
    if(!builtin_active)pet_slot=SlotForSource(source);
    current_kind=model->source.package.header.kind;current_profile=model->source.package.header.profile;
    Hex(pet_digest,model->source.package.header.digest);
    xSemaphoreGive(status_mutex);
}
bool Activate(int source) {
    Mapping checked;
    if(!(source==kBuiltinSpine ? checked.Builtin() : checked.Load(Find(false,SlotForSource(source)))) ||
        checked.package.header.kind==Background)return false;
    const int previous_source=builtin_active?kBuiltinSpine:SourceForSlot(pet_slot);
    // Large Spine parsing peaks at ~5 MB: keep the last frame, release only the
    // runtime, and reload the previous source on any load/render/commit failure.
    model.reset();
    auto candidate=std::make_unique<Model>();
    // Transfer the unique mmap owner; duplicate IDF mappings may share a VA.
    candidate->source=std::move(checked);
    if(candidate->Create(background) && candidate->Render(probe,small,background,nullptr,false,0) && SaveSlot(false,source)) {
        model=std::move(candidate);RecordModel(source);
        xSemaphoreTake(status_mutex,portMAX_DELAY);++switches;xSemaphoreGive(status_mutex);
        return true;
    }
    candidate.reset();
    auto previous=std::make_unique<Model>();
    if(LoadSource(*previous,previous_source) && previous->Render(probe,small,background,nullptr,false,0))model=std::move(previous);
    else {
        ESP_LOGE(kTag,"Previous model could not reload; recovery upload remains available");
        xSemaphoreTake(status_mutex,portMAX_DELAY);current_kind=current_profile=0;pet_digest[0]=0;xSemaphoreGive(status_mutex);
    }
    return false;
}
void EnsureControls() {
    // Called once by Initialize before the HTTP server is started.
    if(!updates)updates=xQueueCreate(1,sizeof(Update*));
    if(!status_mutex)status_mutex=xSemaphoreCreateMutex();
}
bool Authorized(httpd_req_t* req) {
    char token[80]{};
    if(httpd_req_get_hdr_value_str(req,"X-Pet-Token",token,sizeof(token))!=ESP_OK)return false;
    unsigned difference=unsigned(std::strlen(token)^std::strlen(kPetOtaToken));
    for(size_t i=0;i<sizeof(kPetOtaToken)-1;++i)difference|=uint8_t(token[i])^uint8_t(kPetOtaToken[i]);
    return difference==0;
}
esp_err_t Reply(httpd_req_t* req,const char* status,const char* text){httpd_resp_set_status(req,status);httpd_resp_set_type(req,"application/json");return httpd_resp_send(req,text,HTTPD_RESP_USE_STRLEN);}
esp_err_t Status(httpd_req_t* req) {
    if(!Authorized(req))return Reply(req,"401 Unauthorized","{\"error\":\"token required\"}");
    char body[768];xSemaphoreTake(status_mutex,portMAX_DELAY);
    std::snprintf(body,sizeof(body),"{\"ready\":%s,\"firmware_elf_sha256\":\"%s\",\"kind\":%lu,\"profile\":%lu,\"pet_slot\":%d,\"pet_source\":%d,\"bg_slot\":%d,\"pet_sha256\":\"%s\",\"background_sha256\":\"%s\",\"switches\":%u,\"background_updates\":%u,\"psram_free\":%u}",ready?"true":"false",firmware_digest,(unsigned long)current_kind,(unsigned long)current_profile,pet_slot,builtin_active?kBuiltinSpine:SourceForSlot(pet_slot),bg_slot,pet_digest,bg_digest,switches,background_updates,(unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    xSemaphoreGive(status_mutex);return Reply(req,"200 OK",body);
}
esp_err_t Upload(httpd_req_t* req) {
    if(!Authorized(req))return Reply(req,"401 Unauthorized","{\"error\":\"token required\"}");
    if(!operation.TryBegin())return Reply(req,"409 Conflict","{\"error\":\"resource operation in progress\"}");
    struct Release {~Release(){operation.End();}} release;
    const bool bg=std::strcmp(req->uri,"/pet/background")==0;
    xSemaphoreTake(status_mutex,portMAX_DELAY);bool active=ready;bool flash_model_active=current_kind!=0 && !builtin_active;int slot=bg?1-bg_slot:0;xSemaphoreGive(status_mutex);
    if(!active)return Reply(req,"503 Service Unavailable","{\"error\":\"renderer not ready\"}");
    if(req->content_len<96 || req->content_len>(bg?kBgLimit:kPetLimit))return Reply(req,"413 Payload Too Large","{\"error\":\"package size\"}");
    uint8_t buffer[4096];size_t received=0,next_report=262144;Header header{};
    while(received<96){int n=httpd_req_recv(req,reinterpret_cast<char*>(&header)+received,96-received);if(n<=0)return ESP_FAIL;received+=size_t(n);}
    Package p;
    if(!ParseHeader(&header,96,p) || p.total!=req->content_len || (p.header.kind==Background)!=bg)
        return Reply(req,"400 Bad Request","{\"error\":\"header or endpoint mismatch\"}");
    if(!bg){
        if(Find(false,2)) {
            const ModelSlotInfo slots[]={SlotInfo(0),SlotInfo(1),SlotInfo(2)};
            slot=MatchingUploadSlot(pet_slot,!flash_model_active,p.header.kind,p.header.profile,p.total,slots);
            if(slot==-2)return Reply(req,"413 Payload Too Large","{\"error\":\"matching partition size\"}");
            if(slot<0)return Reply(req,"409 Conflict","{\"error\":\"switch to another pet before updating; no compatible inactive slot\"}");
        } else {
            const uint32_t kinds[]={SlotKind(0),SlotKind(1),0};slot=UploadSlot(pet_slot,builtin_active,p.header.kind,kinds,2);
        }
    }
    const auto* partition=Find(bg,slot);
    if(!partition || p.total>partition->size)return Reply(req,"413 Payload Too Large","{\"error\":\"partition size\"}");
    ESP_LOGI(kTag,"Upload start target=%s bytes=%u slot=%d",bg?"background":"model",(unsigned)req->content_len,slot);
    // The reservation also excludes buttons until the render task commits.
    size_t erase_length=(p.total+4095)&~size_t(4095);
    if(esp_partition_erase_range(partition,0,erase_length)!=ESP_OK || esp_partition_write(partition,0,&header,96)!=ESP_OK)
        return Reply(req,"500 Internal Server Error","{\"error\":\"flash write\"}");
    while(received<req->content_len){
        const size_t wanted=std::min(sizeof(buffer),req->content_len-received);
        size_t filled=0;
        while(filled<wanted){
            int n=httpd_req_recv(req,reinterpret_cast<char*>(buffer)+filled,wanted-filled);
            if(n<=0)return ESP_FAIL;
            filled+=size_t(n);
        }
        if(esp_partition_write(partition,received,buffer,filled)!=ESP_OK)return ESP_FAIL;
        received+=filled;
        if(received>=next_report){ESP_LOGI(kTag,"Upload received=%u/%u",(unsigned)received,(unsigned)req->content_len);next_report+=262144;}
        vTaskDelay(1);
    }
    Update request{slot,bg,false,xSemaphoreCreateBinary()};
    if(!request.done)return Reply(req,"503 Service Unavailable","{\"error\":\"memory\"}");
    Update* pointer=&request;
    if(xQueueSend(updates,&pointer,pdMS_TO_TICKS(1000))!=pdTRUE){vSemaphoreDelete(request.done);return Reply(req,"503 Service Unavailable","{\"error\":\"busy\"}");}
    // Keep stack request alive until its sole render-task consumer finishes.
    xSemaphoreTake(request.done,portMAX_DELAY);vSemaphoreDelete(request.done);
    return Reply(req,request.ok?"200 OK":"422 Unprocessable Content",request.ok?"{\"applied\":true}":"{\"applied\":false,\"error\":\"validation/load/commit failed; no activation committed\"}");
}
} // namespace

void SetAcceleration(float x,float y,float z,bool valid) {
    static PictureTilt tracker;
    static unsigned reports=0;
    static bool was_active=false,was_calibrated=false;
    const auto value=tracker.Update(x,y,z,esp_timer_get_time(),valid);
    portENTER_CRITICAL(&tilt_mux);latest_tilt=value;portEXIT_CRITICAL(&tilt_mux);
    if(value.active!=was_active || value.calibrated!=was_calibrated || ++reports%250==0)
        ESP_LOGI(kTag,"picture tilt calibrated=%d active=%d angle=%.1f offset=%.1f accel=[%.2f %.2f %.2f]",value.calibrated,value.active,value.horizontal_deg,value.offset_px,x,y,z);
    was_active=value.active;was_calibrated=value.calibrated;
}

void SeedBackupWifi() {
    if(!kBackupSsid[0])return;
    nvs_handle_t nvs;if(nvs_open("pet_setup",NVS_READWRITE,&nvs)!=ESP_OK)return;
    char previous[65]{};size_t length=sizeof(previous);
    if(nvs_get_str(nvs,"wifi_seed",previous,&length)==ESP_OK && !std::strcmp(previous,kBackupFingerprint)){nvs_close(nvs);return;}
    auto& manager=SsidManager::GetInstance();const auto networks=manager.GetSsidList();
    bool exists=false;for(const auto& item:networks)if(item.ssid==kBackupSsid)exists=true;
    if(!exists && networks.size()>=10){ESP_LOGW(kTag,"Backup Wi-Fi not seeded: saved list full");nvs_close(nvs);return;}
    manager.AddSsid(kBackupSsid,kBackupPassword);
    if(!networks.empty())for(size_t i=0;i<manager.GetSsidList().size();++i)
        if(manager.GetSsidList()[i].ssid==networks.front().ssid){manager.SetDefaultSsid(int(i));break;}
    if(nvs_set_str(nvs,"wifi_seed",kBackupFingerprint)==ESP_OK && nvs_commit(nvs)==ESP_OK)
        ESP_LOGI(kTag,"Private backup Wi-Fi seeded; existing networks retained");
    nvs_close(nvs);
}

bool Initialize() {
    EnsureControls();if(!updates || !status_mutex)return false;
    current_kind=current_profile=0;pet_digest[0]=bg_digest[0]=0;
    Hex(firmware_digest,esp_app_get_description()->app_elf_sha256);
    background=static_cast<uint16_t*>(Psram(kPixels*2));small=static_cast<uint16_t*>(Psram(kPixels*2));probe=static_cast<uint16_t*>(Psram(ATRI_FRAME_PIXELS*2));
    if(!background || !small || !probe)return false;
    atri_runtime_default_background(background);osp_set_allocator(Psram,heap_caps_free);
    pet_slot=ReadSlot(false);bg_slot=ReadSlot(true);
    Mapping bg;
    if(bg.Load(Find(true,bg_slot)) && bg.package.header.kind==Background){std::memcpy(background,bg.package.data[0],kPixels*2);Hex(bg_digest,bg.package.header.digest);}
    const int source=ReadSource();builtin_active=source==kBuiltinSpine;
    auto candidate=std::make_unique<Model>();
    if(LoadSource(*candidate,source) && candidate->Render(probe,small,background,nullptr,false,0)) {
        model=std::move(candidate);RecordModel(source);
    }
    candidate.reset();
    // Recovery uploads remain available even if the initial model is absent.
    xSemaphoreTake(status_mutex,portMAX_DELAY);ready=true;xSemaphoreGive(status_mutex);
    button_ready.store(true);
    ESP_LOGI(kTag,"resource engine ready kind=%lu profile=%lu slot=%d",(unsigned long)current_kind,(unsigned long)current_profile,pet_slot);
    return true;
}
bool Render(uint16_t* full,const AtriInput* input,bool dialogue,float mouth) {
    if(model) {
        if(model->Render(full,small,background,input,dialogue,mouth))return true;
        ESP_LOGE(kTag,"Renderer failed; background and recovery upload remain active");
        model.reset();xSemaphoreTake(status_mutex,portMAX_DELAY);current_kind=current_profile=0;xSemaphoreGive(status_mutex);
    }
    for(int y=0;y<368;++y)for(int x=0;x<448;++x)full[y*448+x]=background[(y/2)*224+x/2];
    return true;
}
bool RequestNextModel() {
    if(!button_ready.load() || !operation.TryBegin())return false;
    Update* pointer=&button_request;
    if(xQueueSend(updates,&pointer,0)==pdTRUE)return true;
    operation.End();return false;
}
const char* ProcessUpdates() {
    Update* request=nullptr;
    if(!updates || xQueueReceive(updates,&request,0)!=pdTRUE)return nullptr;
    bool ok=false;
    if(request->cycle) {
        uint32_t kinds[]={SlotKind(0),SlotKind(1),SlotKind(2)};
        bool builtin_available=kHasBuiltinSpine;
        // Try the next available type. Bad installed packages are skipped; an
        // embedded Spine remains selectable without Wi-Fi or a flash write.
        for(int attempt=0;attempt<kModelSlots+1;++attempt) {
            int source=NextModel(builtin_active?kBuiltinSpine:SourceForSlot(pet_slot),kinds,builtin_available);
            if(source<0)break;
            if(Activate(source)){ok=true;break;}
            if(source==kBuiltinSpine)builtin_available=false;
            else kinds[SlotForSource(source)]=0;
        }
    } else if(request->background) {
        Mapping candidate;
        if(candidate.Load(Find(true,request->slot)) && candidate.package.header.kind==Background && SaveSlot(true,request->slot)) {
            std::memcpy(background,candidate.package.data[0],kPixels*2);
            if(model && model->live)atri_runtime_set_background(model->live,background);
            xSemaphoreTake(status_mutex,portMAX_DELAY);bg_slot=request->slot;Hex(bg_digest,candidate.package.header.digest);++background_updates;xSemaphoreGive(status_mutex);ok=true;
        }
    } else ok=Activate(SourceForSlot(request->slot));
    ESP_LOGI(kTag,"%s update %s slot=%d kind=%lu profile=%lu",request->background?"background":"model",ok?"applied":"rejected",request->slot,(unsigned long)current_kind,(unsigned long)current_profile);
    request->ok=ok;
    if(request->cycle) {
        operation.End();
        if(!ok)return "No other usable pet";
        return current_kind==Live2D?(current_profile==1?"Pet: Klee":current_profile==2?"Pet: ATRI":"Pet: Live2D"):current_kind==Spine?"Pet: Spine":"Pet: Picture";
    }
    xSemaphoreGive(request->done);return nullptr;
}
void StartHttpServer() {
    if(server || !updates || !status_mutex || !esp_netif_get_handle_from_ifkey("WIFI_STA_DEF"))return;
    httpd_config_t config=HTTPD_DEFAULT_CONFIG();config.server_port=8080;config.ctrl_port=32770;config.stack_size=8192;config.max_uri_handlers=3;config.recv_wait_timeout=15;config.send_wait_timeout=15;
    if(httpd_start(&server,&config)!=ESP_OK){server=nullptr;ESP_LOGE(kTag,"resource HTTP start failed");return;}
    httpd_uri_t status{};status.uri="/pet/status";status.method=HTTP_GET;status.handler=Status;httpd_register_uri_handler(server,&status);
    httpd_uri_t upload{};upload.uri="/pet/model";upload.method=HTTP_POST;upload.handler=Upload;httpd_register_uri_handler(server,&upload);
    upload.uri="/pet/background";httpd_register_uri_handler(server,&upload);
    ESP_LOGI(kTag,"authenticated resource HTTP listening on port 8080");
}
unsigned FrameIntervalMs(){return model && model->source.package.header.kind!=Live2D?40:100;}
void Shutdown(){button_ready.store(false);if(server){httpd_stop(server);server=nullptr;}model.reset();heap_caps_free(background);heap_caps_free(small);heap_caps_free(probe);background=small=probe=nullptr;ready=false;}
} // namespace pet
