#!/usr/bin/env python3
"""Build the 比格多栋 EAF directly from the validated 73 PNG frames.

The output follows the EAF reader shipped by esp_emote_gfx 3.0.5:

* outer ``\x89EAF`` header and a frame offset table;
* ``_S`` 8-bit indexed frames;
* one BGRA palette per frame;
* 16 scan lines per RLE block.

The browser-only Packer NEXT is the preferred authoring tool, but it is not
available in headless build environments.  This deterministic builder keeps
the runtime format compatible with the pinned decoder and emits a round-trip
QA image plus a machine-readable manifest.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import struct
from dataclasses import dataclass
from pathlib import Path
from typing import Iterable, Sequence

from PIL import Image, ImageChops, ImageStat


TOOL_NAME = "bigeduodong-eaf-builder"
TOOL_VERSION = "1.0.0"
FRAME_WIDTH = 192
FRAME_HEIGHT = 208
ATLAS_COLUMNS = 8
ATLAS_ROWS = 11
FRAME_COUNT = 73
BLOCK_HEIGHT = 16
EAF_MAGIC = b"\x89EAF"
FRAME_MAGIC = b"\x5a\x5a"


@dataclass(frozen=True)
class FrameResult:
    payload: bytes
    decoded: Image.Image
    rms: tuple[float, float, float]


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def collect_frames(frames_root: Path) -> list[Path]:
    rows = sorted(path for path in frames_root.iterdir() if path.is_dir())
    frame_paths: list[Path] = []
    for row in rows:
        frame_paths.extend(sorted(row.glob("frame-*.png")))

    if len(rows) != ATLAS_ROWS:
        raise ValueError(f"expected {ATLAS_ROWS} row directories, found {len(rows)}")
    if len(frame_paths) != FRAME_COUNT:
        raise ValueError(f"expected {FRAME_COUNT} PNG frames, found {len(frame_paths)}")
    return frame_paths


def composite_black(path: Path) -> Image.Image:
    source = Image.open(path).convert("RGBA")
    if source.size != (FRAME_WIDTH, FRAME_HEIGHT):
        raise ValueError(f"{path}: expected {FRAME_WIDTH}x{FRAME_HEIGHT}, got {source.size}")
    background = Image.new("RGBA", source.size, (0, 0, 0, 255))
    background.alpha_composite(source)
    return background.convert("RGB")


def rle_encode(indices: bytes) -> bytes:
    if not indices:
        return b""

    encoded = bytearray()
    value = indices[0]
    count = 1
    for current in indices[1:]:
        if current == value and count < 255:
            count += 1
            continue
        encoded.extend((count, value))
        value = current
        count = 1
    encoded.extend((count, value))
    return bytes(encoded)


def rle_decode(encoded: bytes, expected_size: int) -> bytes:
    if len(encoded) % 2:
        raise ValueError("RLE payload length is not even")
    decoded = bytearray()
    for offset in range(0, len(encoded), 2):
        decoded.extend(bytes((encoded[offset + 1],)) * encoded[offset])
    if len(decoded) != expected_size:
        raise ValueError(f"RLE decoded {len(decoded)} bytes, expected {expected_size}")
    return bytes(decoded)


def palette_bytes(quantized: Image.Image) -> tuple[bytes, list[tuple[int, int, int]]]:
    palette = quantized.getpalette()
    if palette is None:
        raise ValueError("quantized frame has no palette")
    palette = list(palette[: 256 * 3])
    palette.extend([0] * (256 * 3 - len(palette)))

    rgb_entries: list[tuple[int, int, int]] = []
    bgra = bytearray()
    for index in range(256):
        red, green, blue = palette[index * 3 : index * 3 + 3]
        rgb_entries.append((red, green, blue))
        bgra.extend((blue, green, red, 255))
    return bytes(bgra), rgb_entries


def rgb565_roundtrip(rgb_entries: Sequence[tuple[int, int, int]]) -> list[int]:
    palette: list[int] = []
    for red, green, blue in rgb_entries:
        rgb565 = ((red & 0xF8) << 8) | ((green & 0xFC) << 3) | (blue >> 3)
        out_red = ((rgb565 >> 11) & 0x1F) * 255 // 31
        out_green = ((rgb565 >> 5) & 0x3F) * 255 // 63
        out_blue = (rgb565 & 0x1F) * 255 // 31
        palette.extend((out_red, out_green, out_blue))
    return palette


def build_frame(source: Image.Image) -> FrameResult:
    quantized = source.quantize(
        colors=256,
        method=Image.Quantize.MEDIANCUT,
        dither=Image.Dither.NONE,
    )
    bgra, rgb_entries = palette_bytes(quantized)
    pixels = quantized.tobytes()

    blocks: list[bytes] = []
    block_lengths: list[int] = []
    for y in range(0, FRAME_HEIGHT, BLOCK_HEIGHT):
        start = y * FRAME_WIDTH
        end = start + BLOCK_HEIGHT * FRAME_WIDTH
        compressed = rle_encode(pixels[start:end])
        if rle_decode(compressed, BLOCK_HEIGHT * FRAME_WIDTH) != pixels[start:end]:
            raise ValueError("RLE round-trip failed")
        block = b"\x00" + compressed  # EAF_DEC_ENCODING_RLE
        blocks.append(block)
        block_lengths.append(len(block))

    frame_header = bytearray()
    frame_header.extend(b"_S")
    frame_header.extend(b"\x00")
    frame_header.extend(b"V1.00\x00")
    frame_header.extend(struct.pack("<BHHHH", 8, FRAME_WIDTH, FRAME_HEIGHT, len(blocks), BLOCK_HEIGHT))
    frame_header.extend(struct.pack(f"<{len(block_lengths)}I", *block_lengths))
    frame_payload = FRAME_MAGIC + bytes(frame_header) + bgra + b"".join(blocks)

    decoded = Image.frombytes("P", (FRAME_WIDTH, FRAME_HEIGHT), pixels)
    decoded.putpalette(rgb565_roundtrip(rgb_entries))
    decoded_rgb = decoded.convert("RGB")
    rms = tuple(ImageStat.Stat(ImageChops.difference(source, decoded_rgb)).rms)
    return FrameResult(frame_payload, decoded_rgb, rms)


def build_eaf(frame_results: Sequence[FrameResult]) -> bytes:
    table = bytearray()
    frame_data = bytearray()
    for frame in frame_results:
        table.extend(struct.pack("<II", len(frame.payload), len(frame_data)))
        frame_data.extend(frame.payload)

    body = bytes(table + frame_data)
    checksum = sum(body) & 0xFFFFFFFF
    header = EAF_MAGIC + struct.pack("<III", len(frame_results), checksum, len(body))
    return header + body


def validate_eaf(data: bytes, expected_frames: int) -> None:
    if len(data) < 16 or data[:4] != EAF_MAGIC:
        raise ValueError("invalid EAF magic")
    frame_count, stored_checksum, stored_length = struct.unpack_from("<III", data, 4)
    if frame_count != expected_frames:
        raise ValueError(f"EAF has {frame_count} frames, expected {expected_frames}")
    if stored_length != len(data) - 16:
        raise ValueError(f"stored length {stored_length} != actual {len(data) - 16}")
    checksum = sum(data[16 : 16 + stored_length]) & 0xFFFFFFFF
    if checksum != stored_checksum:
        raise ValueError(f"checksum {checksum:#x} != stored {stored_checksum:#x}")

    table_end = 16 + frame_count * 8
    for index in range(frame_count):
        frame_size, frame_offset = struct.unpack_from("<II", data, 16 + index * 8)
        start = table_end + frame_offset
        end = start + frame_size
        if end > len(data):
            raise ValueError(f"frame {index} lies outside EAF")
        frame = data[start:end]
        if frame[:2] != FRAME_MAGIC or frame[2:4] != b"_S" or frame[11] != 8:
            raise ValueError(f"frame {index} has an invalid EAF frame header")


def build_contact_sheet(frames: Sequence[Image.Image], output: Path) -> None:
    sheet = Image.new(
        "RGB",
        (ATLAS_COLUMNS * FRAME_WIDTH, ATLAS_ROWS * FRAME_HEIGHT),
        (0, 0, 0),
    )
    for index, frame in enumerate(frames):
        row = 0
        column = 0
        remaining = index
        row_counts = (6, 8, 8, 4, 5, 8, 6, 6, 6, 8, 8)
        for row, count in enumerate(row_counts):
            if remaining < count:
                column = remaining
                break
            remaining -= count
        sheet.paste(frame, (column * FRAME_WIDTH, row * FRAME_HEIGHT))
    output.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(output, optimize=True)


def source_digest(frame_paths: Iterable[Path], root: Path) -> str:
    digest = hashlib.sha256()
    for path in frame_paths:
        digest.update(str(path.relative_to(root)).encode("utf-8"))
        digest.update(b"\x00")
        digest.update(path.read_bytes())
    return digest.hexdigest()


def main() -> None:
    project_root = Path(__file__).resolve().parents[1]
    default_frames = (
        project_root
        / "source-package"
        / "pet"
        / "esp32"
        / "frames"
    )

    parser = argparse.ArgumentParser()
    parser.add_argument("--frames", type=Path, default=default_frames)
    parser.add_argument("--output", type=Path, default=project_root / "assets" / "bigeduodong.eaf")
    parser.add_argument("--manifest", type=Path, default=project_root / "assets" / "bigeduodong-eaf.json")
    parser.add_argument("--preview", type=Path, default=project_root / "qa" / "eaf-roundtrip-contact-sheet.png")
    args = parser.parse_args()

    frame_paths = collect_frames(args.frames)
    results: list[FrameResult] = []
    for index, path in enumerate(frame_paths):
        result = build_frame(composite_black(path))
        results.append(result)
        print(f"[{index + 1:02d}/{FRAME_COUNT}] {path.parent.name}/{path.name} rms={max(result.rms):.2f}")

    eaf_data = build_eaf(results)
    validate_eaf(eaf_data, FRAME_COUNT)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(eaf_data)
    build_contact_sheet([result.decoded for result in results], args.preview)

    channel_rms = [value for result in results for value in result.rms]
    manifest = {
        "schema": "bigeduodong-eaf-build-v1",
        "tool": {"name": TOOL_NAME, "version": TOOL_VERSION},
        "decoderTarget": "espressif2022/esp_emote_gfx@3.0.5",
        "format": {
            "container": "EAF",
            "bitDepth": 8,
            "encoding": "RLE",
            "frameWidth": FRAME_WIDTH,
            "frameHeight": FRAME_HEIGHT,
            "blockHeight": BLOCK_HEIGHT,
            "frameCount": FRAME_COUNT,
            "background": "#000000",
        },
        "source": {
            "framesRoot": str(args.frames.resolve()),
            "framesSha256": source_digest(frame_paths, args.frames),
            "atlasSha256": "d9c55c947d9f70b575836cf9c0b5b73baf988d9c1666719a02ae546725a049de",
        },
        "output": {
            "path": str(args.output.resolve()),
            "sizeBytes": len(eaf_data),
            "sha256": sha256_bytes(eaf_data),
            "preview": str(args.preview.resolve()),
            "previewSha256": sha256_file(args.preview),
        },
        "qa": {
            "validatedOuterHeader": True,
            "validatedFrameHeaders": FRAME_COUNT,
            "validatedRleBlocks": FRAME_COUNT * (FRAME_HEIGHT // BLOCK_HEIGHT),
            "rgb565RoundtripAverageChannelRms": sum(channel_rms) / len(channel_rms),
            "rgb565RoundtripWorstChannelRms": max(channel_rms),
        },
    }
    args.manifest.parent.mkdir(parents=True, exist_ok=True)
    args.manifest.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")

    print(f"EAF: {args.output} ({len(eaf_data)} bytes, sha256={manifest['output']['sha256']})")
    print(f"QA:  {args.preview}")
    print(f"Manifest: {args.manifest}")


if __name__ == "__main__":
    main()
