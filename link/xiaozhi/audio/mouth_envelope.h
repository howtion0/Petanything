#ifndef MOUTH_ENVELOPE_H
#define MOUTH_ENVELOPE_H

#include <algorithm>
#include <cstddef>
#include <cstdint>

// Lightweight amplitude animation, not phoneme recognition. Called for 20 ms
// output chunks; no allocation and no dependence on the microphone or volume.
class MouthEnvelope {
public:
    float Process(const int16_t* samples, size_t count) {
        if (samples == nullptr || count == 0) {
            return Reset();
        }
        uint64_t sum = 0;
        for (size_t i = 0; i < count; ++i) {
            const int32_t sample = samples[i];
            sum += sample < 0 ? -sample : sample;
        }
        const float mean = static_cast<float>(sum) / count;
        const float target = std::clamp((mean - 80.0f) / 2120.0f, 0.0f, 1.0f);
        const float rate = target > level_ ? 0.65f : 0.28f;
        level_ += rate * (target - level_);
        if (level_ < 0.01f) {
            level_ = 0.0f;
        }
        return level_;
    }

    float Reset() { return level_ = 0.0f; }

private:
    float level_ = 0.0f;
};

#endif
