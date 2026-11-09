from __future__ import annotations

import json
import shutil
from dataclasses import dataclass
from pathlib import Path
from typing import Any

from PIL import Image


RUNTIME_JSON_KEYS = (
    "Moc",
    "Physics",
    "Pose",
    "DisplayInfo",
    "UserData",
)


@dataclass(frozen=True)
class DistillOptions:
    source_dir: Path
    output_parent: Path
    profile: str = "lvgl"
    texture_max: int = 1024
    texture_format: str = "both"
    output_name: str | None = None
    overwrite: bool = False


@dataclass(frozen=True)
class DistillResult:
    output_dir: Path
    manifest_path: Path
    source_bytes: int
    output_bytes: int


def distill_model(options: DistillOptions) -> DistillResult:
    source_dir = options.source_dir.resolve()
    output_parent = options.output_parent.resolve()

    if not source_dir.is_dir():
        raise FileNotFoundError(f"source directory does not exist: {source_dir}")
    if options.texture_max < 64:
        raise ValueError("--texture-max must be at least 64")
    if options.texture_format not in ("png", "rgb565a8", "both"):
        raise ValueError("--texture-format must be one of: png, rgb565a8, both")

    source_model3 = _find_model3(source_dir)
    source_name = source_dir.name
    output_name = options.output_name or f"{source_name}_{options.profile}_{options.texture_max}"
    output_dir = output_parent / output_name

    if output_dir.exists():
        if not options.overwrite:
            raise FileExistsError(f"output exists, pass --overwrite: {output_dir}")
        shutil.rmtree(output_dir)
    output_dir.mkdir(parents=True)

    with source_model3.open("r", encoding="utf-8") as fp:
        model3 = json.load(fp)

    references = model3.get("FileReferences", {})
    copied_files: list[dict[str, Any]] = []
    texture_entries: list[str] = []
    runtime_texture_entries: list[dict[str, Any]] = []

    for key in RUNTIME_JSON_KEYS:
        value = references.get(key)
        if isinstance(value, str) and value:
            copied_files.append(_copy_runtime_file(source_dir, output_dir, value))

    _copy_motion_and_expression_references(source_dir, output_dir, references, copied_files)

    for index, texture_ref in enumerate(references.get("Textures", [])):
        distilled_texture = _distill_texture(
            source_dir=source_dir,
            output_dir=output_dir,
            texture_ref=texture_ref,
            texture_index=index,
            texture_max=options.texture_max,
            texture_format=options.texture_format,
        )
        if distilled_texture.png_ref:
            texture_entries.append(distilled_texture.png_ref)
        else:
            texture_entries.append(texture_ref)
        runtime_texture_entries.append(
            {
                "source": texture_ref,
                "width": distilled_texture.width,
                "height": distilled_texture.height,
                "png": distilled_texture.png_ref,
                "rgb565": distilled_texture.rgb565_ref,
                "a8": distilled_texture.a8_ref,
            }
        )

    references["Textures"] = texture_entries
    model3["FileReferences"] = references

    output_model3 = output_dir / f"{output_name}.model3.json"
    with output_model3.open("w", encoding="utf-8") as fp:
        json.dump(model3, fp, ensure_ascii=False, indent=2)
        fp.write("\n")

    manifest = {
        "format": "openlive2d.distilled-model.v1",
        "source": str(source_dir),
        "source_model3": source_model3.name,
        "output_name": output_name,
        "profile": options.profile,
        "texture_max": options.texture_max,
        "texture_format": options.texture_format,
        "files": copied_files,
        "textures": texture_entries,
        "runtime_textures": runtime_texture_entries,
        "source_bytes": _dir_size(source_dir),
        "output_bytes": _dir_size(output_dir),
        "notes": [
            "moc3 is copied unchanged",
            "editor files such as psd/cmo3 are intentionally excluded",
        ],
    }
    manifest_path = output_dir / "openlive2d_distill_manifest.json"
    with manifest_path.open("w", encoding="utf-8") as fp:
        json.dump(manifest, fp, ensure_ascii=False, indent=2)
        fp.write("\n")

    return DistillResult(
        output_dir=output_dir,
        manifest_path=manifest_path,
        source_bytes=manifest["source_bytes"],
        output_bytes=manifest["output_bytes"],
    )


def _find_model3(source_dir: Path) -> Path:
    expected = source_dir / f"{source_dir.name}.model3.json"
    if expected.exists():
        return expected

    candidates = sorted(source_dir.glob("*.model3.json"))
    if len(candidates) == 1:
        return candidates[0]
    if not candidates:
        raise FileNotFoundError(f"no .model3.json found in {source_dir}")
    raise ValueError(f"multiple .model3.json files found in {source_dir}; use one model per directory")


def _copy_runtime_file(source_dir: Path, output_dir: Path, relative_name: str) -> dict[str, Any]:
    source = source_dir / relative_name
    if not source.exists():
        raise FileNotFoundError(f"referenced file missing: {source}")
    target = output_dir / relative_name
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source, target)
    return {"path": relative_name, "bytes": target.stat().st_size}


def _copy_motion_and_expression_references(
    source_dir: Path,
    output_dir: Path,
    references: dict[str, Any],
    copied_files: list[dict[str, Any]],
) -> None:
    motions = references.get("Motions", {})
    if isinstance(motions, dict):
        for entries in motions.values():
            if isinstance(entries, list):
                for entry in entries:
                    if isinstance(entry, dict):
                        _copy_optional_reference(source_dir, output_dir, entry.get("File"), copied_files)
                        _copy_optional_reference(source_dir, output_dir, entry.get("Sound"), copied_files)

    expressions = references.get("Expressions", [])
    if isinstance(expressions, list):
        for entry in expressions:
            if isinstance(entry, dict):
                _copy_optional_reference(source_dir, output_dir, entry.get("File"), copied_files)


def _copy_optional_reference(
    source_dir: Path,
    output_dir: Path,
    relative_name: Any,
    copied_files: list[dict[str, Any]],
) -> None:
    if isinstance(relative_name, str) and relative_name:
        copied_files.append(_copy_runtime_file(source_dir, output_dir, relative_name))


@dataclass(frozen=True)
class DistilledTexture:
    width: int
    height: int
    png_ref: str | None
    rgb565_ref: str | None
    a8_ref: str | None


def _distill_texture(
    source_dir: Path,
    output_dir: Path,
    texture_ref: str,
    texture_index: int,
    texture_max: int,
    texture_format: str,
) -> DistilledTexture:
    source = source_dir / texture_ref
    if not source.exists():
        raise FileNotFoundError(f"referenced texture missing: {source}")

    texture_dir = f"textures_{texture_max}"
    png_ref: str | None = None
    rgb565_ref: str | None = None
    a8_ref: str | None = None

    with Image.open(source) as image:
        image = image.convert("RGBA")
        width, height = image.size
        scale = min(1.0, float(texture_max) / float(max(width, height)))
        if scale < 1.0:
            next_size = (max(1, round(width * scale)), max(1, round(height * scale)))
            image = image.resize(next_size, Image.Resampling.LANCZOS)
        width, height = image.size

        if texture_format in ("png", "both"):
            png_ref = f"{texture_dir}/texture_{texture_index:02d}.png"
            png_target = output_dir / png_ref
            png_target.parent.mkdir(parents=True, exist_ok=True)
            image.save(png_target, optimize=True)

        if texture_format in ("rgb565a8", "both"):
            raw_dir = f"{texture_dir}_rgb565a8"
            rgb565_ref = f"{raw_dir}/texture_{texture_index:02d}.rgb565"
            a8_ref = f"{raw_dir}/texture_{texture_index:02d}.a8"
            rgb565_target = output_dir / rgb565_ref
            a8_target = output_dir / a8_ref
            rgb565_target.parent.mkdir(parents=True, exist_ok=True)
            _write_rgb565_a8(image, rgb565_target, a8_target)

    return DistilledTexture(
        width=width,
        height=height,
        png_ref=png_ref,
        rgb565_ref=rgb565_ref,
        a8_ref=a8_ref,
    )


def _write_rgb565_a8(image: Image.Image, rgb565_path: Path, a8_path: Path) -> None:
    with rgb565_path.open("wb") as rgb_fp, a8_path.open("wb") as alpha_fp:
        for r, g, b, a in image.getdata():
            pixel = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
            rgb_fp.write(pixel.to_bytes(2, "little"))
            alpha_fp.write(bytes((a,)))


def _dir_size(path: Path) -> int:
    return sum(item.stat().st_size for item in path.rglob("*") if item.is_file())
