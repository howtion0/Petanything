#!/usr/bin/env python3
import argparse
import platform
import shutil
import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[3]
LINUX_X11_EXE = ROOT / "build/linux-x86_64/lvgl_x11/examples/linux_lvgl_x11/OpenLive2DLinuxLVGLX11"


def ensure_linux_x11_renderer(auto_build):
    if LINUX_X11_EXE.exists():
        return LINUX_X11_EXE
    if not auto_build:
        raise SystemExit(f"renderer not found: {LINUX_X11_EXE}")
    if not shutil.which("cmake"):
        raise SystemExit("cmake not found; build linux-x86_64-lvgl_x11 first")
    subprocess.check_call(["cmake", "--preset", "linux-x86_64-lvgl_x11"], cwd=ROOT)
    subprocess.check_call(["cmake", "--build", "--preset", "linux-x86_64-lvgl_x11"], cwd=ROOT)
    if not LINUX_X11_EXE.exists():
        raise SystemExit(f"renderer build finished but executable is missing: {LINUX_X11_EXE}")
    return LINUX_X11_EXE


def main():
    parser = argparse.ArgumentParser(description="Run a generated action in the native Live2D preview renderer.")
    parser.add_argument("action_file", nargs="?", default="tools/action_editor/models/atri/examples/raise_combo.openlive2d_action.json")
    parser.add_argument("--model", default="ATRI_lvgl_1024")
    parser.add_argument("--seconds", type=int, default=6)
    parser.add_argument("--update-ms", type=int, default=33)
    parser.add_argument("--no-build", action="store_true")
    parser.add_argument("--filter", choices=["nearest", "bilinear"], default="bilinear")
    parser.add_argument("--aa", choices=["none", "edge"], default="edge")
    args = parser.parse_args()

    system = platform.system().lower()
    if system != "linux":
        raise SystemExit(f"auto preview currently supports Linux/X11 only, current system: {platform.system()}")

    action_file = (ROOT / args.action_file).resolve() if not Path(args.action_file).is_absolute() else Path(args.action_file)
    if not action_file.exists():
        raise SystemExit(f"action file not found: {action_file}")

    exe = ensure_linux_x11_renderer(auto_build=not args.no_build)
    cmd = [
        str(exe),
        "--model", args.model,
        "--action-file", str(action_file),
        "--seconds", str(args.seconds),
        "--update-ms", str(args.update_ms),
        "--filter", args.filter,
        "--aa", args.aa,
    ]
    print(" ".join(cmd))
    raise SystemExit(subprocess.call(cmd, cwd=ROOT))


if __name__ == "__main__":
    main()
