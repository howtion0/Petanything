#!/usr/bin/env python3
"""Apply or check the esp_emote_gfx 3.0.5 final-frame correction.

The imported component is a local override, outside Component Manager's cache.
Use --component when preparing a fresh 3.0.5 component checkout.
"""
import argparse
from pathlib import Path
import re


def main():
    root = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--component", type=Path,
                        default=root / "components/espressif2022__esp_emote_gfx")
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    manifest = args.component / "idf_component.yml"
    source = args.component / "src/widget/anim/gfx_anim_decoder_eaf.c"
    if not manifest.is_file() or not source.is_file():
        parser.error("missing local esp_emote_gfx component; see INTEGRATION.md")
    if not re.search(r"(?m)^version:\s*['\"]?3\.0\.5['\"]?\s*$", manifest.read_text()):
        parser.error("only esp_emote_gfx 3.0.5 is supported by this patch")
    content = source.read_text()
    fixed = "return total_frames > 0 ? total_frames : 0;"
    broken = "return total_frames > 0 ? (total_frames - 1) : 0;"
    if content.count(fixed) == 1 and broken not in content:
        print("EAF final-frame patch: PASS (already applied)")
        return
    if args.check:
        parser.error("EAF final-frame patch is not applied")
    if content.count(broken) != 1 or fixed in content:
        parser.error("unexpected decoder source; refusing an ambiguous patch")
    source.write_text(content.replace(broken, fixed))
    print("EAF final-frame patch: applied")


if __name__ == "__main__":
    main()
