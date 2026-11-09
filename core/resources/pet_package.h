#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cmath>

namespace pet {
constexpr size_t kHeaderSize = 96, kPetLimit = 0x300000, kBgLimit = 0x30000;
enum Kind : uint32_t { Live2D=1, Spine=2, Picture=3, Background=4 };
struct Header {
    char magic[8];
    uint32_t version, kind, width, height, sizes[4], profile;
    float x, y, scale;
    uint32_t reserved[2];
    uint8_t digest[32];
};
static_assert(sizeof(Header)==kHeaderSize);
struct Package {
    Header header{};
    const uint8_t* data[4]{};
    size_t total=0;
};
// Bounded header parsing, also compiled by host tests. Digest verification is separate.
inline bool ParseHeader(const void* bytes, size_t available, Package& out) {
    out={};
    if (!bytes || available<kHeaderSize) return false;
    Header h; std::memcpy(&h,bytes,sizeof(h));
    if (std::memcmp(h.magic,"PETPAK1\0",8) || h.version!=1 || h.kind<1 || h.kind>4 ||
        h.reserved[0] || h.reserved[1] || !h.width || !h.height || h.width>2048 || h.height>2048 ||
        !std::isfinite(h.x) || !std::isfinite(h.y) || !std::isfinite(h.scale)) return false;
    size_t total=kHeaderSize;
    for (unsigned i=0;i<4;++i) {
        if (h.sizes[i]>kPetLimit) return false;
        size_t padded=(size_t(h.sizes[i])+3)&~size_t(3);
        if (padded>kPetLimit-total) return false;
        total+=padded;
    }
    const uint32_t pixels=h.width*h.height;
    if (h.kind==Live2D && (h.sizes[0]<64 || h.sizes[1]!=pixels*2 || h.sizes[2]!=pixels || (h.profile!=1 && h.profile!=2 && h.profile!=3) || (h.profile!=3 && h.sizes[3]) || (h.profile==3 && h.sizes[3]<8))) return false;
    if (h.kind==Spine && (h.sizes[0]<40 || h.sizes[1]<10 || h.sizes[2]!=pixels*2 || h.sizes[3]!=pixels || h.profile || h.scale<=0 || h.scale>10 || std::fabs(h.x)>4096 || std::fabs(h.y)>4096)) return false;
    if (h.kind==Picture && (h.width!=192 || h.height!=208 || h.sizes[0]!=73*8 || !h.sizes[1] || h.sizes[2] || h.sizes[3] || (h.profile!=73 && h.profile!=74))) return false;
    if (h.kind==Picture && h.profile==74 && (h.scale<0.1f || h.scale>0.8f || h.x<0 || h.x>224 || h.y<0 || h.y>184)) return false;
    if (h.kind==Background && (h.width!=224 || h.height!=184 || h.sizes[0]!=224*184*2 || h.sizes[1] || h.sizes[2] || h.sizes[3] || h.profile)) return false;
    out.header=h; out.total=total;
    return true;
}
inline bool BindSections(const void* bytes,size_t size,Package& out) {
    if (!ParseHeader(bytes,size,out) || out.total!=size) return false;
    size_t offset=kHeaderSize;
    for (unsigned i=0;i<4;++i) {out.data[i]=static_cast<const uint8_t*>(bytes)+offset;offset+=(out.header.sizes[i]+3)&~size_t(3);}
    if (out.header.kind==Live2D && out.header.profile==3) {
        uint32_t w,h;std::memcpy(&w,out.data[3],4);std::memcpy(&h,out.data[3]+4,4);
        if(!w || !h || w>2048 || h>2048 || out.header.sizes[3]!=8+w*h*3) return false;
    }
    if (out.header.kind==Spine && *out.data[0]!='{') return false;
    if (out.header.kind==Picture) {
        size_t end=0;
        for (unsigned i=0;i<73;++i) {
            uint32_t offset,length;
            std::memcpy(&offset,out.data[0]+i*8,4);std::memcpy(&length,out.data[0]+i*8+4,4);
            if(offset!=end || length<6 || offset>out.header.sizes[1] || length>out.header.sizes[1]-offset) return false;
            end=offset+length;
        }
        if(end!=out.header.sizes[1]) return false;
    }
    return true;
}
} // namespace pet
