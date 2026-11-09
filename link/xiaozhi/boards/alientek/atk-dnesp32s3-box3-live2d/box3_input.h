#pragma once
#include <cstddef>
#include <cstdint>

struct Box3Touch {
    bool pressed;
    uint16_t x, y;
};

// CHSC5432 28-byte event, 240x320 native -> 320x240 landscape.
// Packet layout: Alientek touch example; release bit: upstream Zephyr chsc5x.
inline Box3Touch DecodeBox3Touch(const uint8_t* p, size_t size) {
    if (!p || size < 28 || p[0] != 0xff || (p[1] & 15) == 0 ||
        (p[1] & 15) > 5 || (p[6] & 0x40)) return {};
    const int raw_x = p[2] + ((p[5] & 15) << 8);
    const int raw_y = p[3] + ((p[5] >> 4) << 8);
    if (raw_x >= 240 || raw_y >= 320) return {};
    return {true, static_cast<uint16_t>(raw_y), static_cast<uint16_t>(239 - raw_x)};
}
