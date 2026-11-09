from __future__ import annotations

import argparse
from pathlib import Path

from .distill import DistillOptions, distill_model


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Create a lightweight OpenLive2D runtime resource package."
    )
    parser.add_argument("--source", required=True, type=Path, help="Source model directory.")
    parser.add_argument(
        "--output",
        required=True,
        type=Path,
        help="Output parent directory, usually assets/resources.",
    )
    parser.add_argument("--profile", default="lvgl", help="Profile name used in output naming.")
    parser.add_argument(
        "--texture-max",
        default=1024,
        type=int,
        help="Maximum texture edge in pixels.",
    )
    parser.add_argument(
        "--texture-format",
        choices=("png", "rgb565a8", "both"),
        default="both",
        help="Texture output format. 'both' keeps PNG compatibility and emits RGB565+A8 raw files.",
    )
    parser.add_argument(
        "--name",
        default=None,
        help="Override output model name. Defaults to <source>_<profile>_<texture-max>.",
    )
    parser.add_argument(
        "--overwrite",
        action="store_true",
        help="Replace an existing output directory.",
    )
    return parser


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    result = distill_model(
        DistillOptions(
            source_dir=args.source,
            output_parent=args.output,
            profile=args.profile,
            texture_max=args.texture_max,
            texture_format=args.texture_format,
            output_name=args.name,
            overwrite=args.overwrite,
        )
    )
    print(f"distilled: {result.output_dir}")
    print(f"source bytes: {result.source_bytes}")
    print(f"runtime bytes: {result.output_bytes}")
    print(f"saved bytes: {result.source_bytes - result.output_bytes}")
    print(f"manifest: {result.manifest_path}")
    return 0
