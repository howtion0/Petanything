"""Prepare the user-supplied Klee atlas for the embedded renderer."""
import argparse
import io
import json
import zipfile
from pathlib import Path

import numpy as np
from PIL import Image

parser = argparse.ArgumentParser()
parser.add_argument("archive", type=Path)
parser.add_argument("--edge", type=int, default=512)
args = parser.parse_args()
output = Path(__file__).resolve().parents[1] / "live2d_components/atri_runtime/assets/klee"
output.mkdir(parents=True, exist_ok=True)
with zipfile.ZipFile(args.archive) as archive:
    model = archive.read("kli1/kelit.moc3")
    source = Image.open(io.BytesIO(archive.read("kli1/kelit.8192/texture_00.png"))).convert("RGBA")
    # Filter premultiplied alpha to keep transparent atlas edges clean.
    atlas = source.convert("RGBa").resize((args.edge, args.edge), Image.Resampling.LANCZOS).convert("RGBA")
    atlas.save(output / "texture_00.png", optimize=True)
    pixels = np.asarray(atlas, dtype=np.uint16)
    rgb = ((pixels[:, :, 0] >> 3) << 11) | ((pixels[:, :, 1] >> 2) << 5) | (pixels[:, :, 2] >> 3)
    (output / "texture_00.rgb565").write_bytes(rgb.astype("<u2").tobytes())
    (output / "texture_00.a8").write_bytes(pixels[:, :, 3].astype("u1").tobytes())
    (output / "kelit.moc3").write_bytes(model)
    for name in ("kelit.cdi3.json", "kelit.model3.json"):
        (output / name).write_bytes(archive.read("kli1/" + name))
    print(json.dumps({"source_size": source.size, "output_size": atlas.size,
                      "moc_bytes": len(model), "texture_bytes": args.edge ** 2 * 3,
                      "output": str(output)}, ensure_ascii=False))
