#!/usr/bin/env python3
import os
import struct
import time
import st7796_test as lcd

EVENT = "/dev/input/event1"
W, H = 480, 320

def color565(r, g, b):
    return ((r & 0xf8) << 8) | ((g & 0xfc) << 3) | (b >> 3)

def set_window(fd, x0, y0, x1, y1):
    lcd.cmd(fd, 0x2A, [(x0 >> 8) & 255, x0 & 255, (x1 >> 8) & 255, x1 & 255])
    lcd.cmd(fd, 0x2B, [(y0 >> 8) & 255, y0 & 255, (y1 >> 8) & 255, y1 & 255])
    lcd.tx(fd, [0x2C], True)
    lcd.gpio_write(lcd.GPIO_DC, 1)

def fill_rect(fd, x0, y0, x1, y1, c):
    x0, y0 = max(0, x0), max(0, y0)
    x1, y1 = min(W - 1, x1), min(H - 1, y1)
    if x0 > x1 or y0 > y1:
        return
    set_window(fd, x0, y0, x1, y1)
    row = c.to_bytes(2, "big") * (x1 - x0 + 1)
    for _ in range(y0, y1 + 1):
        os.write(fd, row)

def draw_touch(fd, x, y):
    # Calibrated for this board/module in landscape:
    # raw X 480..799 -> display Y 0..319, raw Y 479..0 -> display X 0..479.
    x, y = 479 - y, x - 480
    x = max(0, min(W - 1, x))
    y = max(0, min(H - 1, y))
    for radius, col in ((24, color565(0, 80, 255)),
                        (17, color565(0, 255, 120)),
                        (10, color565(255, 255, 255))):
        fill_rect(fd, x - radius, y - radius, x + radius, y + radius, color565(0, 0, 0))
        # Draw a compact square-ring approximation around the touch point.
        fill_rect(fd, x - radius, y - 2, x + radius, y + 2, col)
        fill_rect(fd, x - 2, y - radius, x + 2, y + radius, col)
        time.sleep(0.06)
    fill_rect(fd, x - 5, y - 5, x + 5, y + 5, color565(255, 40, 40))

def main():
    fd = lcd.spi_open()
    lcd.init(fd)
    fill_rect(fd, 0, 0, W - 1, H - 1, color565(0, 0, 0))
    touch = os.open(EVENT, os.O_RDONLY)
    x = y = None
    try:
        while True:
            raw = os.read(touch, 16)  # 32-bit ARM input_event
            if len(raw) != 16:
                continue
            sec, usec, typ, code, value = struct.unpack("<IIHHi", raw)
            if typ == 3 and code in (0, 53):
                x = value
            elif typ == 3 and code in (1, 54):
                y = value
            elif typ == 0 and code == 0 and value == 0 and x is not None and y is not None:
                draw_touch(fd, x, y)
    finally:
        os.close(touch)
        os.close(fd)

if __name__ == "__main__":
    main()
