#!/usr/bin/env python3
"""Restore ignored links after restoring .local from your own local backup."""
import argparse
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Only check; create nothing")
    args = parser.parse_args()
    entries = json.loads((ROOT / "catalog/local-links.json").read_text())["links"]
    failures = 0
    for entry in entries:
        path = ROOT / entry["path"]
        target = (path.parent / entry["target"]).resolve()
        # Both the link location and destination are constrained to the workspace.
        path.parent.resolve().relative_to(ROOT)
        target.relative_to(ROOT / ".local")
        if not target.exists():
            print("MISSING local data: " + entry["path"])
            failures += 1
        elif path.is_symlink() and path.resolve() == target:
            print("OK " + entry["path"])
        elif path.exists() or path.is_symlink():
            print("CONFLICT (kept unchanged): " + entry["path"])
            failures += 1
        elif args.check:
            print("MISSING link: " + entry["path"])
            failures += 1
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.symlink_to(entry["target"], target_is_directory=target.is_dir())
            print("RESTORED " + entry["path"])
    return bool(failures)


if __name__ == "__main__":
    raise SystemExit(main())

