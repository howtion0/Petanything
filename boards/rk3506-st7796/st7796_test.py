#!/usr/bin/env python3
import errno
import fcntl
import os
import struct
import time

SPI_IOC_WR_MODE = 0x40016b01
SPI_IOC_WR_BITS_PER_WORD = 0x40016b03
SPI_IOC_WR_MAX_SPEED_HZ = 0x40046b04

SPI = "/dev/spidev1.0"
GPIO_DC = 2
GPIO_RST = 3
GPIO_BL = 4
WIDTH = 480
HEIGHT = 320

def gpio_write(n, value):
    path = f"/sys/class/gpio/gpio{n}"
    if not os.path.isdir(path):
        try:
            with open("/sys/class/gpio/export", "w") as f:
                f.write(str(n))
        except OSError as e:
            if e.errno != errno.EBUSY:
                raise
        for _ in range(20):
            if os.path.isdir(path):
                break
            time.sleep(0.01)
    with open(path + "/direction", "w") as f:
        f.write("out")
    with open(path + "/value", "w") as f:
        f.write("1" if value else "0")

def spi_open():
    fd = os.open(SPI, os.O_RDWR)
    fcntl.ioctl(fd, SPI_IOC_WR_MODE, bytes([0]))
    fcntl.ioctl(fd, SPI_IOC_WR_BITS_PER_WORD, bytes([8]))
    fcntl.ioctl(fd, SPI_IOC_WR_MAX_SPEED_HZ, struct.pack("I", 8000000))
    return fd

def tx(fd, data, command=False):
    gpio_write(GPIO_DC, 1 if not command else 0)
    os.write(fd, bytes(data))

def cmd(fd, c, data=()):
    tx(fd, [c], True)
    if data:
        tx(fd, data, False)

def init(fd):
    gpio_write(GPIO_BL, 0)
    gpio_write(GPIO_RST, 0)
    time.sleep(0.05)
    gpio_write(GPIO_RST, 1)
    time.sleep(0.12)
    cmd(fd, 0x01)
    time.sleep(0.15)
    cmd(fd, 0x11)
    time.sleep(0.12)
    cmd(fd, 0xF0, [0xC3])
    cmd(fd, 0xF0, [0x96])
    # Landscape: 480x320, BGR + row/column exchange.
    cmd(fd, 0x36, [0x28])
    cmd(fd, 0x3A, [0x55])
    cmd(fd, 0xB4, [0x01])
    cmd(fd, 0xB6, [0x80, 0x02, 0x3B])
    cmd(fd, 0xC1, [0x06])
    cmd(fd, 0xC2, [0xA7])
    cmd(fd, 0xC5, [0x18])
    cmd(fd, 0xE0, [0xF0,0x09,0x0B,0x06,0x04,0x15,0x2F,0x54,0x42,0x3C,0x17,0x14,0x18,0x1B])
    cmd(fd, 0xE1, [0xE0,0x09,0x0B,0x06,0x04,0x03,0x2B,0x43,0x42,0x3B,0x16,0x14,0x17,0x1B])
    cmd(fd, 0xF0, [0x3C])
    cmd(fd, 0xF0, [0x69])
    cmd(fd, 0x21)
    cmd(fd, 0x29)
    gpio_write(GPIO_BL, 1)

def fill(fd, rgb565):
    cmd(fd, 0x2A, [0x00,0x00,0x01,0xDF])
    cmd(fd, 0x2B, [0x00,0x00,0x01,0x3F])
    tx(fd, [0x2C], True)
    gpio_write(GPIO_DC, 1)
    chunk = 4096
    line = bytes(rgb565)
    for _ in range((320 * 480 * 2 + chunk - 1) // chunk):
        os.write(fd, line[:chunk])
        line = line[chunk:]

def main():
    with open("/tmp/st7796.rgb565", "rb") as f:
        image = f.read()
    if len(image) != WIDTH * HEIGHT * 2:
        raise SystemExit(f"bad image size: {len(image)}")
    fd = spi_open()
    try:
        init(fd)
        fill(fd, image)
    finally:
        os.close(fd)

if __name__ == "__main__":
    main()
