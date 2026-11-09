#pragma once
#include "pet_compositor.h"

namespace pet::picture {
struct Gesture { bool tap=false,jump_started=false,drag_started=false,released=false; int dx=0,dy=0; };
// Render-task owned; timestamps and touch coordinates are supplied by the adapter.
// A short press is a tap; hold 550ms, jump for 2s, then grab without snapping.
class Drag {
    enum class Phase { Idle, Pending, Jumping, Dragging, Ignored };
    Phase phase_=Phase::Idle;
    int64_t since_=0;
    int start_x_=0,start_y_=0,grip_x_=0,grip_y_=0;
    Rect position_{};
public:
    void Reset(Rect r) {position_=r;phase_=Phase::Idle;}
    Rect Position() const {return position_;}
    bool Busy() const {return phase_!=Phase::Idle;}
    bool Jumping() const {return phase_==Phase::Jumping;}
    bool Dragging() const {return phase_==Phase::Dragging;}
    Gesture Update(bool down,int x,int y,int64_t now,bool dialogue,Rect displayed,int cw,int ch) {
        Gesture out;
        if(dialogue) {phase_=down?Phase::Ignored:Phase::Idle;return out;}
        if(!down) {
            out.tap=phase_==Phase::Pending;
            out.released=phase_==Phase::Dragging;
            phase_=Phase::Idle;return out;
        }
        if(phase_==Phase::Idle) {
            if(!Fits(displayed,cw,ch) || x<displayed.x || y<displayed.y ||
               x>=displayed.x+displayed.width || y>=displayed.y+displayed.height) {
                phase_=Phase::Ignored;return out;
            }
            phase_=Phase::Pending;since_=now;start_x_=x;start_y_=y;
            // Adopt the visible position once, including any current tilt offset.
            position_=displayed;
        }
        if(phase_==Phase::Pending) {
            if(std::abs(x-start_x_)>8 || std::abs(y-start_y_)>8){phase_=Phase::Ignored;return out;}
            if(now-since_>=550000){phase_=Phase::Jumping;since_=now;out.jump_started=true;}
        } else if(phase_==Phase::Jumping && now-since_>=2000000) {
            phase_=Phase::Dragging;grip_x_=x-position_.x;grip_y_=y-position_.y;out.drag_started=true;
        } else if(phase_==Phase::Dragging && Fits(position_,cw,ch)) {
            const int nx=std::clamp(x-grip_x_,0,cw-position_.width);
            const int ny=std::clamp(y-grip_y_,0,ch-position_.height);
            out.dx=nx-position_.x;out.dy=ny-position_.y;position_.x=nx;position_.y=ny;
        }
        return out;
    }
};
} // namespace pet::picture
