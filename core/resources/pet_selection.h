#pragma once
#include "pet_package.h"
#include <atomic>

namespace pet {
constexpr int kBuiltinSpine = 2;

// Keep persisted source 2 as built-in Spine; the optional third flash slot is 3.
constexpr int kModelSlots = 3;
inline int SourceForSlot(int slot) { return slot<2?slot:slot+1; }
inline int SlotForSource(int source) { return source==kBuiltinSpine?-1:source<2?source:source-1; }

// Cycle installed models, including multiple models of the same kind.
// Headers are hints only; the render task validates/loads before committing.
inline int NextModel(int current_source, const uint32_t slots[kModelSlots], bool builtin=true) {
    int order[kModelSlots+1],count=0;
    for(uint32_t kind=Live2D;kind<=Picture;++kind) {
        bool found=false;
        for(int slot=0;slot<kModelSlots;++slot)if(slots[slot]==kind){order[count++]=SourceForSlot(slot);found=true;}
        if(kind==Spine && !found && builtin)order[count++]=kBuiltinSpine;
    }
    for(int i=0;i<count;++i)if(order[i]==current_source)return count>1?order[(i+1)%count]:-1;
    return count?order[0]:-1;
}

inline int UploadSlot(int last_slot, bool builtin, uint32_t kind, const uint32_t slots[kModelSlots], int count) {
    if (builtin) {
        // No flash model is live: prefer the last matching model, then same kind.
        if(last_slot>=0 && last_slot<count && slots[last_slot]==kind)return last_slot;
        for(int slot=0;slot<count;++slot)if(slots[slot]==kind)return slot;
    }
    for(int slot=0;slot<count;++slot)if(slot!=last_slot && !slots[slot])return slot;
    return (last_slot+1)%count;
}

struct ModelSlotInfo { uint32_t kind=0,profile=0;size_t capacity=0; };
// Unequal, dedicated model slots: retain unrelated installed models. -1 means
// active/no matching free slot; -2 means a matching/free slot is too small.
inline int MatchingUploadSlot(int active_slot,bool builtin,uint32_t kind,uint32_t profile,
                              size_t bytes,const ModelSlotInfo slots[kModelSlots]) {
    bool too_small=false;
    for(int i=0;i<kModelSlots;++i)if(slots[i].kind==kind && slots[i].profile==profile) {
        if(!builtin && i==active_slot)continue;
        if(bytes<=slots[i].capacity)return i;
        too_small=true;
    }
    for(int i=0;i<kModelSlots;++i)if(!slots[i].kind && slots[i].capacity && (builtin || i!=active_slot)) {
        if(bytes<=slots[i].capacity)return i;
        too_small=true;
    }
    return too_small?-2:-1;
}

// Cross-task reservation, not a mutex held by one task and released by another.
// Held from BEFORE flash erase / local enqueue until activation has finished.
class ResourceOperation {
    std::atomic<bool> busy_{false};
public:
    bool TryBegin() { bool idle=false; return busy_.compare_exchange_strong(idle,true); }
    void End() { busy_.store(false); }
};
} // namespace pet
