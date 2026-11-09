"""Host tests of the actual viewport and CHSC event decoder (no hardware)."""
import pathlib
import shutil
import subprocess
import tempfile
import unittest


class Box3InputTests(unittest.TestCase):
    def test_touch_release_bounds_and_viewport(self):
        root = pathlib.Path(__file__).resolve().parents[2]
        compiler = shutil.which("c++")
        if not compiler:
            self.skipTest("C++ compiler unavailable")
        with tempfile.TemporaryDirectory() as tmp:
            source = pathlib.Path(tmp) / "input.cc"
            binary = pathlib.Path(tmp) / "input-test"
            source.write_text(r'''
#include "display/pet_viewport.h"
#include "boards/alientek/atk-dnesp32s3-box3-live2d/box3_input.h"
#include <cassert>
int main() {
    auto v = PetViewport::Fit(448, 368, 320, 240);
    assert(v.scale == 166 && v.width == 290 && v.height == 238);
    assert(v.x == 15 && v.y == 1);
    uint16_t x = 55, y = 66;
    assert(!v.ToLogical(14, 100, x, y) && x == 55 && y == 66);
    assert(!v.ToLogical(15, 0, x, y));
    assert(!v.ToLogical(305, 100, x, y));
    assert(!v.ToLogical(100, 239, x, y));
    assert(v.ToLogical(15, 1, x, y) && x == 0 && y == 0);
    assert(v.ToLogical(160, 120, x, y) && x == 223 && y == 183);
    for (int py = v.y; py < v.y + v.height; ++py)
        for (int px = v.x; px < v.x + v.width; ++px) {
            assert(v.ToLogical(px, py, x, y));
            assert(x < 448 && y < 368);
        }
    auto identity = PetViewport::Fit(448, 368, 448, 368);
    assert(identity.ToLogical(447, 367, x, y) && x == 447 && y == 367);
    assert(!PetViewport::Fit(0, 368, 320, 240).ToLogical(0, 0, x, y));
    uint8_t p[28]{};
    assert(!DecodeBox3Touch(p, sizeof(p)).pressed);
    assert(!DecodeBox3Touch(nullptr, 28).pressed);
    p[0] = 0xff; p[1] = 1;
    auto t = DecodeBox3Touch(p, sizeof(p));
    assert(t.pressed && t.x == 0 && t.y == 239);
    p[2] = 239; p[3] = 63; p[5] = 0x10; // native (239,319)
    t = DecodeBox3Touch(p, sizeof(p));
    assert(t.pressed && t.x == 319 && t.y == 0);
    assert(!DecodeBox3Touch(p, 7).pressed);
    p[2] = 240; assert(!DecodeBox3Touch(p, 28).pressed);
    p[2] = 100; p[3] = 64; assert(!DecodeBox3Touch(p, 28).pressed);
    p[3] = 0; p[5] = 0; p[6] = 0x40;
    assert(!DecodeBox3Touch(p, 28).pressed); // release even if count remains one
    p[6] = 0; p[1] = 0; assert(!DecodeBox3Touch(p, 28).pressed);
    p[1] = 6; assert(!DecodeBox3Touch(p, 28).pressed);
    p[1] = 1; p[0] = 0xfe; assert(!DecodeBox3Touch(p, 28).pressed);
}
''')
            subprocess.run([compiler, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                            "-fsanitize=address,undefined", "-I", str(root / "main"),
                            str(source), "-o", str(binary)], check=True, capture_output=True)
            subprocess.run([str(binary)], check=True, timeout=15)
