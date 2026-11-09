#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace pet {
struct TiltSample {
    bool available=false, calibrated=false, active=false;
    float horizontal_deg=0, offset_px=0;
    uint32_t sequence=0;
    int64_t time_us=0;
};

// Accelerometer-only adaptation of frames/main/pet_motion.c: gravity LPF,
// relative inclination and bounded position (never double-integrate motion).
// No gyro/pickup claim: enter at 10 degrees, release below 7 with hysteresis.
class PictureTilt {
    float zero_=0, filtered_=0, offset_=0, previous_=0;
    unsigned calibration_=0;
    int64_t previous_time_=0, candidate_since_=0;
    bool active_=false;
    uint32_t sequence_=0;
public:
    TiltSample Update(float x,float y,float z,int64_t now,bool valid=true) {
        const float norm=std::sqrt(x*x+y*y+z*z);
        if(!valid || !std::isfinite(norm) || norm<0.5f || norm>1.8f) {
            calibration_=0;active_=false;previous_time_=candidate_since_=0;offset_=0;
            return {};
        }
        const float angle=std::asin(std::clamp(x/norm,-1.f,1.f))*57.2957795f;
        if(previous_time_ && now-previous_time_>200000)calibration_=0;
        const float dt=previous_time_?std::clamp(float(now-previous_time_)/1000000.f,0.001f,0.1f):0.02f;
        previous_time_=now;
        TiltSample result;result.available=true;result.time_us=now;result.sequence=++sequence_;
        if(calibration_<80) {
            if(norm<0.8f || norm>1.2f || (calibration_ && std::fabs(angle-previous_)>1.5f))calibration_=0;
            previous_=angle;
            zero_=(zero_*calibration_+angle)/float(calibration_+1);++calibration_;
            filtered_=zero_;offset_=0;active_=false;candidate_since_=0;
            result.calibrated=calibration_==80;
            return result;
        }
        // Same 0.08/10ms gravity-filter time scale as the original controller.
        filtered_+=(1.f-std::pow(0.92f,dt/0.01f))*(angle-filtered_);
        result.calibrated=true;result.horizontal_deg=filtered_-zero_;
        const bool change=active_?std::fabs(result.horizontal_deg)<7:std::fabs(result.horizontal_deg)>=10;
        if(change) {
            if(!candidate_since_)candidate_since_=now;
            if(now-candidate_since_>=(active_?400000:80000)){active_=!active_;candidate_since_=0;}
        } else candidate_since_=0;
        const float target=active_?std::clamp(result.horizontal_deg,-40.f,40.f):0.f;
        // Original 2px/degree in a half-size logical canvas, +/-40px bounded.
        offset_+=(1.f-std::pow(0.72f,dt/0.01f))*(target-offset_);
        result.offset_px=offset_;result.active=active_;return result;
    }
};

} // namespace pet
