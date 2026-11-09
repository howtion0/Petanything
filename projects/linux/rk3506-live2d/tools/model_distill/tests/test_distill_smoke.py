import tempfile
import unittest
from pathlib import Path

from PIL import Image

from openlive2d_model_distill import distill_model
from openlive2d_model_distill.distill import DistillOptions


class DistillSmokeTest(unittest.TestCase):
    def test_distill_rewrites_texture_and_keeps_runtime_files(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            source = tmp_path / "Demo"
            source.mkdir()
            (source / "Demo.moc3").write_bytes(b"moc")
            (source / "Demo.physics3.json").write_text("{}", encoding="utf-8")
            texture_dir = source / "Demo.2048"
            texture_dir.mkdir()
            Image.new("RGBA", (128, 64), (255, 0, 0, 255)).save(texture_dir / "texture_00.png")
            (source / "Demo.model3.json").write_text(
                """{
  "Version": 3,
  "FileReferences": {
    "Moc": "Demo.moc3",
    "Textures": ["Demo.2048/texture_00.png"],
    "Physics": "Demo.physics3.json"
  }
}
""",
                encoding="utf-8",
            )

            result = distill_model(
                DistillOptions(
                    source_dir=source,
                    output_parent=tmp_path,
                    profile="lvgl",
                    texture_max=64,
                )
            )

            self.assertTrue((result.output_dir / "Demo_lvgl_64.model3.json").exists())
            self.assertEqual((result.output_dir / "Demo.moc3").read_bytes(), b"moc")
            self.assertTrue((result.output_dir / "textures_64" / "texture_00.png").exists())
            with Image.open(result.output_dir / "textures_64" / "texture_00.png") as image:
                self.assertEqual(image.size, (64, 32))


if __name__ == "__main__":
    unittest.main()
