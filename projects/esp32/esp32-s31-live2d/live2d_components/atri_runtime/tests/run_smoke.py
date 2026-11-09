#!/usr/bin/env python3
"""Compile the real runtime/core/renderer and embedded assets with host sanitizers."""

from pathlib import Path
import os
import subprocess
import sys
import tempfile


def main():
    tests = Path(__file__).resolve().parent
    runtime = tests.parent
    components = runtime.parent
    core = components / "openlive2d_core"
    renderer = components / "openlive2d_renderer"
    with tempfile.TemporaryDirectory(prefix="atri-runtime-smoke-") as temporary:
        work = Path(temporary)
        assembly = [".section __TEXT,__const" if sys.platform == "darwin" else ".section .rodata"]
        asset_specs = (
            ("kelit.moc3", runtime / "assets/klee", "kelit.moc3"),
            ("texture_00.rgb565", runtime / "assets/klee", "texture_00.rgb565"),
            ("texture_00.a8", runtime / "assets/klee", "texture_00.a8"),
            ("atri_model.moc3", runtime / "assets", "ATRI.moc3"),
            ("atri_texture_00.rgb565", runtime / "assets", "texture_00.rgb565"),
            ("atri_texture_00.a8", runtime / "assets", "texture_00.a8"),
            ("room_window_240x320.rgb565", runtime / "assets", "room_window_240x320.rgb565"),
        )
        for symbol_name, folder, source_name in asset_specs:
            symbol = "_binary_" + symbol_name.replace(".", "_")
            assembly += [
                ".p2align 6",
                f".globl {symbol}_start",
                f"{symbol}_start:",
                f'.incbin "{folder / source_name}"',
                f".globl {symbol}_end",
                f"{symbol}_end:",
            ]
        assets = work / "assets.S"
        assets.write_text("\n".join(assembly) + "\n")
        binary = work / "runtime_smoke"
        command = [
            os.environ.get("CC", "clang"), "-std=gnu11", "-g", "-O1",
            "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
            "-Wno-incompatible-pointer-types",
        ]
        for include in (tests / "stubs", runtime / "include", core / "include", renderer / "include"):
            command += ["-I", str(include)]
        command += [str(path) for path in sorted((core / "src").glob("*.c"))]
        command += [
            str(renderer / "src/lvgl_renderer.c"), str(runtime / "atri_runtime.c"),
            str(tests / os.environ.get("RUNTIME_TEST_SOURCE", "runtime_smoke.c")), str(assets), "-lm", "-o", str(binary),
        ]
        subprocess.run(command, check=True)
        environment = os.environ.copy()
        environment["UBSAN_OPTIONS"] = "halt_on_error=1:print_stacktrace=1"
        subprocess.run([str(binary)], env=environment, check=True)


if __name__ == "__main__":
    main()
