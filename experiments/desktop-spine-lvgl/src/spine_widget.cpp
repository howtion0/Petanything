#include "spine_widget.h"
#include "raster.h"
#include <spine/spine.h>
#include <spine/SkeletonRenderer.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include "stb_image.h"
namespace spine { SpineExtension *getDefaultExtension(){ return new DefaultSpineExtension(); } }
struct Texture { sl_texture view{}; ~Texture(){stbi_image_free((void*)view.rgba);} };
class Loader: public spine::TextureLoader {
public:
    std::string error;
    void load(spine::AtlasPage &page,const spine::String &path) override {
        auto t=std::make_unique<Texture>();int channels;
        t->view.rgba=stbi_load(path.buffer(),&t->view.width,&t->view.height,&channels,4);
        if(!t->view.rgba){error="Cannot load PNG: "+std::string(path.buffer());return;}
        t->view.pma=page.pma;page.width=t->view.width;page.height=t->view.height;page.texture=t.release();
    }
    void unload(void *texture) override {delete static_cast<Texture*>(texture);}
};
struct sl_player {
    Loader loader;
    std::unique_ptr<spine::Atlas> atlas;
    std::unique_ptr<spine::SkeletonData> data;
    std::unique_ptr<spine::Skeleton> skeleton;
    std::unique_ptr<spine::AnimationStateData> state_data;
    std::unique_ptr<spine::AnimationState> state;
    spine::SkeletonRenderer renderer;
    std::vector<uint32_t> pixels;
    lv_image_dsc_t image{};
    lv_obj_t *obj=nullptr;
    int width,height;float x=0,y=0,scale=1;
    ~sl_player(){if(obj) {lv_obj_delete(obj);lv_image_cache_drop(&image);}}
};
extern "C" sl_player *sl_create(lv_obj_t *parent,int width,int height,const char *atlas_path,const char *skeleton_path,const char *animation,char *error,unsigned error_size) {
    try {
        if(!parent||!atlas_path||!skeleton_path||!animation||width<1||height<1||width>4096||height>4096) throw std::runtime_error("Invalid player arguments");
        auto p=std::make_unique<sl_player>();p->width=width;p->height=height;
        p->atlas=std::make_unique<spine::Atlas>(atlas_path,&p->loader);
        if(!p->loader.error.empty()) throw std::runtime_error(p->loader.error);
        if(p->atlas->getPages().size()==0) throw std::runtime_error("Atlas is empty or missing");
        std::string path=skeleton_path;
        if(path.size()>=5&&path.substr(path.size()-5)==".skel") {
            spine::SkeletonBinary reader(p->atlas.get());p->data.reset(reader.readSkeletonDataFile(skeleton_path));
            if(!p->data) throw std::runtime_error(reader.getError().buffer());
        }else{
            spine::SkeletonJson reader(p->atlas.get());p->data.reset(reader.readSkeletonDataFile(skeleton_path));
            if(!p->data) throw std::runtime_error(reader.getError().buffer());
        }
        if(!p->data->findAnimation(animation)) throw std::runtime_error("Animation not found: "+std::string(animation));
        p->skeleton=std::make_unique<spine::Skeleton>(p->data.get());
        p->state_data=std::make_unique<spine::AnimationStateData>(p->data.get());
        p->state=std::make_unique<spine::AnimationState>(p->state_data.get());
        p->state->setAnimation(0,animation,true);
        p->pixels.resize((size_t)width*height,0xff182431);
        p->image.header.magic=LV_IMAGE_HEADER_MAGIC;
        p->image.header.cf=LV_COLOR_FORMAT_XRGB8888;
        p->image.header.w=width;p->image.header.h=height;p->image.header.stride=width*4;
        p->image.data_size=p->pixels.size()*4;p->image.data=(const uint8_t*)p->pixels.data();
        p->obj=lv_image_create(parent);lv_image_set_src(p->obj,&p->image);
        if(error&&error_size) error[0]=0;
        return p.release();
    }catch(const std::exception &e){if(error&&error_size) std::snprintf(error,error_size,"%s",e.what());return nullptr;}
}
extern "C" void sl_transform(sl_player *p,float x,float y,float scale){if(p&&std::isfinite(x)&&std::isfinite(y)&&std::isfinite(scale)){p->x=x;p->y=y;p->scale=scale;}}
extern "C" void sl_update(sl_player *p,float dt){
    if(!p||!std::isfinite(dt)||dt<0)return;
    p->state->update(dt);p->state->apply(*p->skeleton);
    p->skeleton->update(dt);p->skeleton->updateWorldTransform(spine::Physics_Update);
    std::fill(p->pixels.begin(),p->pixels.end(),0xff182431);
    for(auto *cmd=p->renderer.render(*p->skeleton);cmd;cmd=cmd->next){
        auto *texture=static_cast<Texture*>(cmd->texture);if(!texture)continue;
        for(int i=0;i+2<cmd->numIndices;i+=3){
            sl_vertex vertices[3];
            for(int j=0;j<3;j++){int k=cmd->indices[i+j];vertices[j]={p->x+cmd->positions[k*2]*p->scale,p->y-cmd->positions[k*2+1]*p->scale,cmd->uvs[k*2],cmd->uvs[k*2+1],cmd->colors[k],cmd->darkColors[k]};}
            sl_triangle(p->pixels.data(),p->width,p->height,&texture->view,vertices,(int)cmd->blendMode);
        }
    }
    lv_image_cache_drop(&p->image);lv_obj_invalidate(p->obj);
}
extern "C" void sl_destroy(sl_player *p){delete p;}

extern "C" int sl_set_skin(sl_player *p,const char *name){
    if(!p||!name)return 0;
    auto *skin=p->data->findSkin(name);if(!skin)return 0;
    p->skeleton->setSkin(skin);p->skeleton->setSlotsToSetupPose();return 1;
}
