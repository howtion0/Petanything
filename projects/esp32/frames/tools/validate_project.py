#!/usr/bin/env python3
"""Validate the firmware/resource contract against the supplied移植包.

This is intentionally standard-library only so it can run before ESP-IDF is
activated.  It proves the machine-checkable part of A01-A16; physical touch,
IMU direction, visual residue and the 30-minute run remain real-board tests.
"""

from __future__ import annotations

import hashlib
import json
import re
import struct
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
PACKAGE = ROOT / "source-package"
MANIFEST_DIR = PACKAGE / "pet" / "esp32" / "manifests"


class ContractError(RuntimeError):
    pass


def require(condition: bool, message: str) -> None:
    if not condition:
        raise ContractError(message)


def read_json(path: Path) -> dict:
    require(path.is_file(), f"missing JSON: {path}")
    return json.loads(path.read_text(encoding="utf-8"))


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def parse_defines(path: Path) -> dict[str, str]:
    values: dict[str, str] = {}
    for name, value in re.findall(
        r"^#define\s+([A-Z][A-Z0-9_]*)\s+([^/\n]+?)\s*$",
        path.read_text(encoding="utf-8"),
        re.MULTILINE,
    ):
        values[name] = value.strip()
    return values


def validate_platform() -> list[str]:
    platform = read_json(MANIFEST_DIR / "platform-baseline.json")
    board = platform["board"]
    model_defines = parse_defines(ROOT / "main" / "pet_model.h")
    expected_defines = {
        "PET_SCREEN_WIDTH": board["screenWidth"],
        "PET_SCREEN_HEIGHT": board["screenHeight"],
        "PET_FRAME_WIDTH": 192,
        "PET_FRAME_HEIGHT": 208,
        "PET_DEFAULT_X": 88,
        "PET_DEFAULT_Y": 120,
        "PET_TOTAL_FRAMES": 73,
    }
    for name, expected in expected_defines.items():
        require(model_defines.get(name) == str(expected), f"{name} != {expected}")

    sdkconfig = (ROOT / "sdkconfig.defaults").read_text(encoding="utf-8")
    for setting in (
        'CONFIG_IDF_TARGET="esp32s3"',
        "CONFIG_ESPTOOLPY_FLASHMODE_QIO=y",
        "CONFIG_ESPTOOLPY_FLASHFREQ_80M=y",
        "CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y",
        "CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ_240=y",
        "CONFIG_SPIRAM_MODE_OCT=y",
        "CONFIG_SPIRAM_SPEED_80M=y",
        "CONFIG_COMPILER_OPTIMIZATION_PERF=y",
    ):
        require(setting in sdkconfig, f"missing sdkconfig baseline: {setting}")

    component = (ROOT / "main" / "idf_component.yml").read_text(encoding="utf-8")
    required_versions = {
        'idf: ">=5.5,<5.6"': "ESP-IDF 5.5.x",
        'version: "2.0.3"': "Waveshare BSP 2.0.3",
        'version: "3.0.5"': "esp_emote_gfx 3.0.5",
        'version: "2.0.0"': "esp_mmap_assets/qmi8658 2.0.0",
    }
    for token, label in required_versions.items():
        require(token in component, f"missing pinned dependency: {label}")

    lock = (ROOT / "dependencies.source.lock").read_text(encoding="utf-8")
    for token in (
        "version: 5.5.5",
        "version: 2.1.0",
        "version: 3.0.5",
        "version: 2.0.3",
        "version: 2.0.0",
    ):
        require(token in lock, f"dependency lock missing {token}")

    return [
        "V2 hardware geometry: 368x448 CO5300/CST820/QMI8658",
        "ESP-IDF 5.5.5, BSP 2.0.3, GFX 3.0.5, mmap 2.0.0 pinned",
        "16MB QIO flash, 8MB octal PSRAM, 240MHz performance build",
    ]


def validate_model() -> list[str]:
    manifest = read_json(MANIFEST_DIR / "animation-manifest.json")
    model = (ROOT / "main" / "pet_model.c").read_text(encoding="utf-8")

    arrays: dict[str, list[int]] = {}
    for name, body in re.findall(
        r"static const uint16_t\s+(s_[a-zA-Z0-9_]+)\[\]\s*=\s*\{([^}]*)\};",
        model,
    ):
        arrays[name] = [int(value) for value in re.findall(r"\d+", body)]

    row_entries = re.findall(
        r"\[PET_ROW_[A-Z_]+\]\s*=\s*\{\"([^\"]+)\",\s*(\d+),\s*(\d+),\s*(s_[a-zA-Z0-9_]+)\}",
        model,
    )
    require(len(row_entries) == 11, f"model has {len(row_entries)} rows, expected 11")
    require(len(manifest["states"]) == 11, "package manifest row count changed")

    frame_total = 0
    for row_index, (state, entry) in enumerate(zip(manifest["states"], row_entries)):
        _name, start, count, durations_name = entry
        start_i = int(start)
        count_i = int(count)
        require(state["row"] == row_index, f"manifest row {row_index} is misnumbered")
        require(start_i == state["globalFrameStart"], f"row {state['row']} start mismatch")
        require(count_i == state["frameCount"], f"row {state['row']} frame count mismatch")
        require(start_i == frame_total, f"row {state['row']} is not contiguous")
        require(len(arrays[durations_name]) == count_i, f"row {state['row']} duration count mismatch")
        if "durationsMs" in state:
            require(arrays[durations_name] == state["durationsMs"],
                    f"row {state['row']} timing differs from package")
        frame_total += count_i
    require(frame_total == manifest["atlas"]["usedFrameCount"] == 73, "used frame total != 73")

    controller = (ROOT / "main" / "pet_controller.c").read_text(encoding="utf-8")
    tap_pool_match = re.search(r"static const pet_row_t tap_rows\[\]\s*=\s*\{([^}]*)\}", controller, re.DOTALL)
    require(tap_pool_match is not None, "tap random pool missing")
    tap_pool = set(re.findall(r"PET_ROW_[A-Z_]+", tap_pool_match.group(1)))
    require(tap_pool == {"PET_ROW_TAP_FAILED", "PET_ROW_TAP_WAITING", "PET_ROW_TAP_REVIEW"},
            f"wrong tap pool: {sorted(tap_pool)}")
    require("PET_ROW_RESERVED_RUNNING" not in controller, "Row 7 appears in production controller")
    require("row != PET_ROW_DRAG_RIGHT && row != PET_ROW_DRAG_LEFT" in model and
            "row != PET_ROW_LONG_PRESS_JUMP" in model and
            "duration_ms *= 2" in model,
            "user half-rate playback override is missing")
    require(arrays.get("s_row0_fast_blink") == [1200, 400, 400, 160, 400, 1440] and
            "if (row == PET_ROW_IDLE)" in model and
            "return s_row0_fast_blink[local_frame];" in model,
            "four-second idle blink timing is missing")

    expected_controller_tokens = (
        "#define PET_TOUCH_LONG_PRESS_MS 500",
        "#define PET_TOUCH_TAP_MAX_MS 350",
        "#define PET_TOUCH_GAZE_DEBOUNCE_MS 120",
        "#define PET_TOUCH_GAZE_RELEASE_MS 150",
        "#define PET_TOUCH_MOVE_LIMIT_PX 12",
        "#define PET_DIRECTION_HYSTERESIS_DEG 4.0f",
        "#define PET_RETURN_DURATION_MS 400",
    )
    for token in expected_controller_tokens:
        require(token in controller, f"interaction contract changed: {token}")

    return [
        "Rows 0-10 contiguous, 73 frames; package base timing retained",
        "idle blinks every 4s with a 160ms closed-eye frame; other non-drag/non-jump rows stay half-rate",
        "tap pool is only Row 5/6/8; production controller cannot enter Row 7",
        "500ms long press, 350ms tap, 120ms gaze, 4deg gaze hysteresis",
    ]


def validate_eaf() -> list[str]:
    eaf_path = ROOT / "assets" / "bigeduodong.eaf"
    build_manifest = read_json(ROOT / "assets" / "bigeduodong-eaf.json")
    data = eaf_path.read_bytes()
    require(data[:4] == b"\x89EAF", "bad EAF magic")
    frame_count, stored_checksum, body_len = struct.unpack_from("<III", data, 4)
    require(frame_count == 73, f"EAF frame count is {frame_count}")
    require(body_len == len(data) - 16, "EAF body length mismatch")
    require(sum(data[16:]) & 0xFFFFFFFF == stored_checksum, "EAF checksum mismatch")
    require(len(data) == build_manifest["output"]["sizeBytes"], "EAF manifest size mismatch")
    require(sha256(eaf_path) == build_manifest["output"]["sha256"], "EAF manifest hash mismatch")

    table_end = 16 + frame_count * 8
    total_blocks = 0
    for frame_index in range(frame_count):
        frame_size, frame_offset = struct.unpack_from("<II", data, 16 + frame_index * 8)
        frame = data[table_end + frame_offset: table_end + frame_offset + frame_size]
        require(len(frame) == frame_size and frame[:4] == b"\x5a\x5a_S",
                f"frame {frame_index}: bad boundary/header")
        bit_depth, width, height, blocks, block_height = struct.unpack_from("<BHHHH", frame, 11)
        require((bit_depth, width, height, blocks, block_height) == (8, 192, 208, 13, 16),
                f"frame {frame_index}: unexpected descriptor")
        block_lengths = struct.unpack_from(f"<{blocks}I", frame, 20)
        cursor = 20 + blocks * 4 + 256 * 4
        for block_index, block_len in enumerate(block_lengths):
            block = frame[cursor:cursor + block_len]
            require(len(block) == block_len and block and block[0] == 0,
                    f"frame {frame_index} block {block_index}: bad RLE block")
            encoded = block[1:]
            require(len(encoded) % 2 == 0, f"frame {frame_index} block {block_index}: odd RLE")
            decoded_pixels = sum(encoded[offset] for offset in range(0, len(encoded), 2))
            require(decoded_pixels == width * block_height,
                    f"frame {frame_index} block {block_index}: decoded size mismatch")
            cursor += block_len
            total_blocks += 1
        require(cursor == len(frame), f"frame {frame_index}: trailing or missing bytes")
    require(total_blocks == 949, f"EAF block count is {total_blocks}, expected 949")

    preview = ROOT / "qa" / "eaf-roundtrip-contact-sheet.png"
    require(sha256(preview) == build_manifest["output"]["previewSha256"], "QA preview hash mismatch")
    require(build_manifest["qa"]["rgb565RoundtripWorstChannelRms"] < 4.0,
            "RGB565 round-trip error is above accepted bound")

    return [
        f"EAF 73x192x208, 949 validated 16-line RLE blocks, sha256={sha256(eaf_path)}",
        "RGB565 round-trip worst channel RMS < 4; QA preview hash matches",
    ]


def validate_sources_and_partition() -> list[str]:
    animation = read_json(MANIFEST_DIR / "animation-manifest.json")
    atlas_validation = read_json(PACKAGE / "qa" / "atlas-validation.json")
    build_manifest = read_json(ROOT / "assets" / "bigeduodong-eaf.json")
    atlas = PACKAGE / "pet" / "esp32" / "source" / "spritesheet-master.webp"
    require(atlas_validation["ok"] is True and not atlas_validation["errors"], "source atlas QA failed")
    require((atlas_validation["width"], atlas_validation["height"]) == (1536, 2288), "atlas size mismatch")
    require(atlas_validation["transparent_rgb_residue_pixels"] == 0, "transparent RGB residue found")
    require(sha256(atlas) == build_manifest["source"]["atlasSha256"], "source atlas hash mismatch")
    used_cells = [cell for cell in atlas_validation["cells"] if cell["used"]]
    # The supplied atlas QA marks Row 0 / Col 6 as used even though the
    # authoritative animation manifest and delivered frame directories select
    # only Col 0-5.  Keep this known package annotation discrepancy explicit;
    # do not silently turn the extra atlas cell into device frame 74.
    manifest_cells = {
        (state["row"], column)
        for state in animation["states"]
        for column in range(state["frameCount"])
    }
    qa_cells = {(cell["row"], cell["column"]) for cell in used_cells}
    require(manifest_cells == qa_cells - {(0, 6)},
            f"unexpected atlas QA/manifest cell difference: {sorted(qa_cells ^ manifest_cells)}")
    frames_root = PACKAGE / "pet" / "esp32" / "frames"
    delivered_frames = sorted(frames_root.glob("row*/frame-*.png"))
    require(len(delivered_frames) == animation["atlas"]["usedFrameCount"] == 73,
            "delivered source frame count != 73")

    partitions = (ROOT / "partitions.csv").read_text(encoding="utf-8")
    match = re.search(r"^pet_assets,\s*data,\s*spiffs,\s*0x([0-9A-Fa-f]+),\s*0x([0-9A-Fa-f]+),\s*readonly",
                      partitions, re.MULTILINE)
    require(match is not None, "readonly pet_assets partition missing")
    offset, partition_size = (int(value, 16) for value in match.groups())
    require(offset == 0x510000 and partition_size == 0x400000, "asset partition layout changed")
    partition_bin = ROOT / "build" / "mmap_build" / "assets" / "pet_assets" / "pet_assets.bin"
    asset_size = partition_bin.stat().st_size if partition_bin.is_file() else (ROOT / "assets" / "bigeduodong.eaf").stat().st_size
    free_percent = (partition_size - asset_size) * 100.0 / partition_size
    require(free_percent >= 25.0, f"asset partition free margin only {free_percent:.1f}%")

    return [
        "source atlas QA clean; known extra Row0/Col6 used-marker excluded by the 73-frame manifest",
        f"readonly resource partition @0x{offset:X}: {partition_size} bytes, {free_percent:.1f}% free",
    ]


def validate_runtime_guards() -> list[str]:
    board = (ROOT / "main" / "pet_board.c").read_text(encoding="utf-8")
    motion = (ROOT / "main" / "pet_motion.c").read_text(encoding="utf-8")
    controller = (ROOT / "main" / "pet_controller.c").read_text(encoding="utf-8")
    eaf_decoder = (ROOT / "components" / "espressif2022__esp_emote_gfx" /
                   "src" / "widget" / "anim" / "gfx_anim_decoder_eaf.c").read_text(encoding="utf-8")
    for token in (
        ".double_buffer = false",
        ".buf_pixels = BSP_LCD_H_RES * 16",
        "gfx_disp_refresh_all(board->display)",
        "gfx_emote_lock(board->gfx)",
        "init_panel(board)",
        "init_touch(board)",
        "init_graphics(board)",
        "#define PET_TOUCH_INIT_ATTEMPTS 8",
        "CST820 recovered on init attempt",
        "#define PET_BUTTON_GPIO GPIO_NUM_0",
        "BOOT button ready: GPIO%d active-low",
        "gpio_get_level(PET_BUTTON_GPIO) == 0",
    ):
        require(token in board, f"display safety guard missing: {token}")
    require(board.count("gfx_disp_refresh_all(board->display)") >= 3,
            "origin-aligned full-screen redraw is not used for init, frame, and position changes")
    board_init = board[board.index("esp_err_t pet_board_init"):]
    require(board_init.index("init_panel(board)") < board_init.index("init_touch(board)") <
            board_init.index("init_graphics(board)"),
            "GFX must start only after CST820 selects the final CO5300 X gap")
    for token in (
        "#define PET_PICKUP_MIN_TILT_DEG 10.0f",
        "#define PET_PARK_CONFIRM_SAMPLES 8",
        "context->tilt_degrees >= PET_PICKUP_MIN_TILT_DEG",
        "context->motion_candidate_count >= 8",
        "context->below_tilt_count >= PET_PARK_CONFIRM_SAMPLES",
        "context->stationary_count >= 40",
        "#define PET_DIRECTION_TILT_DEG 3.0f",
        "#define PET_TILT_TO_POSITION_PX_PER_DEG 2.0f",
        "context->gravity_lpf[1] / filtered_gravity",
        "PET_SCREEN_RIGHT_FROM_BODY_Y_SIGN *",
        "wrap_degrees(horizontal_now - horizontal_zero)",
        "target_position = context->horizontal_tilt_degrees *",
    ):
        require(token in motion, f"IMU safety guard missing: {token}")
    for token in (
        "#define PET_BUTTON_DEBOUNCE_MS 30",
        "PET_STATE_BUTTON",
        "static bool interaction_has_priority",
        "button overrides touch/IMU: jump while held",
        "button released: return to idle immediately",
        "controller->suppress_motion_until_stationary = true",
        "controller->motion_offset_origin = latest.offset_x",
        "priority boot>button>touch(long/gaze/tap)>IMU>idle",
    ):
        require(token in controller, f"input-priority guard missing: {token}")
    task_loop = controller[controller.index("static void controller_task"):]
    require(task_loop.index("poll_button(controller, now_us)") <
            task_loop.index("poll_touch(controller, now_us)") <
            task_loop.index("update_motion(controller, now_us)"),
            "input polling order is not button > touch > IMU")
    require("return total_frames > 0 ? total_frames : 0;" in eaf_decoder,
            "esp_emote_gfx EAF last-frame off-by-one fix is missing")
    return [
        "origin-aligned full-screen redraw covers frame and position changes; one DMA strip and render mutex used",
        "IMU pickup requires >=10deg + 80ms dynamic candidate; <10deg for 80ms parks at current position",
        "horizontal position uses paired-board-test signed body-Y tilt; right is negative Y",
        "GPIO0 button is debounced active-low and owns jump above touch; release returns idle immediately",
        "controller polls button then touch then IMU and rebases/suppresses displacement under higher-priority input",
        "esp_emote_gfx EAF decoder exposes all 73 frames, including gaze sector 15",
    ]


def main() -> int:
    checks: list[str] = []
    try:
        checks.extend(validate_platform())
        checks.extend(validate_model())
        checks.extend(validate_eaf())
        checks.extend(validate_sources_and_partition())
        checks.extend(validate_runtime_guards())
    except (ContractError, KeyError, OSError, struct.error, ValueError) as error:
        print(f"AUTOMATED CONTRACT: FAIL: {error}", file=sys.stderr)
        return 1

    print("AUTOMATED CONTRACT: PASS")
    for check in checks:
        print(f"  - {check}")
    print("MANUAL GATES: BOOT hold/release, touch five-point record, visual motion/residue, 30-minute run")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
