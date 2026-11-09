#pragma once
#include <algorithm>
#include <cstdint>

// Same 8.8 fixed-point scale used by LVGL. No board or ESP-IDF dependency.
struct PetViewport {
    int source_width, source_height, width, height, x, y, scale;
    static PetViewport Fit(int sw, int sh, int dw, int dh) {
        if (sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0) return {};
        int scale = std::min(dw * 256 / sw, dh * 256 / sh);
        if (scale <= 0) return {};
        int w = sw * scale / 256, h = sh * scale / 256;
        return {sw, sh, w, h, (dw - w) / 2, (dh - h) / 2, scale};
    }
    bool ToLogical(int px, int py, uint16_t& lx, uint16_t& ly) const {
        if (scale <= 0 || px < x || py < y || px >= x + width || py >= y + height)
            return false;
        lx = std::min(source_width - 1, (px - x) * 256 / scale);
        ly = std::min(source_height - 1, (py - y) * 256 / scale);
        return true;
    }
};
