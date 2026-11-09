#!/usr/bin/env python3
import os
import struct
import time

fd = os.open('/dev/input/event1', os.O_RDONLY)
last = None
end = time.time() + 30
try:
    while time.time() < end:
        raw = os.read(fd, 16)
        if len(raw) != 16:
            continue
        _, _, typ, code, value = struct.unpack('<IIHHi', raw)
        if typ == 3 and code in (0, 53):
            last = value
        elif typ == 3 and code in (1, 54):
            y = value
        elif typ == 1 and code == 330 and value == 1 and last is not None:
            print('DOWN', last, y, flush=True)
        elif typ == 3 and code == 57 and value >= 0:
            pass
finally:
    os.close(fd)
