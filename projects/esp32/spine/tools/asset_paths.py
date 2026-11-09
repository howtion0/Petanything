"""Local-only asset location, shared by offline preparation tools."""
import os
from pathlib import Path

def assets_dir():
    return Path(os.environ.get("OPENSPINE_ASSETS_DIR", Path(__file__).resolve().parents[4] / ".local/assets/esp32-spine"))
