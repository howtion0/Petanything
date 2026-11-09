"""Root CLI contracts: explicit supported board/backend selection and no execution on dry-run."""
import argparse
import importlib.util
from pathlib import Path
import unittest
from unittest.mock import patch

spec = importlib.util.spec_from_file_location("petctl", Path(__file__).parents[1] / "petctl.py")
petctl = importlib.util.module_from_spec(spec)
spec.loader.exec_module(petctl)

class WorkflowTests(unittest.TestCase):
    def test_v2_frames_selection(self):
        args = argparse.Namespace(project=None, board="waveshare-amoled-v2", backend="frames")
        self.assertEqual(petctl.select_target(petctl.catalog(), args)["id"], "esp32-frames")

    def test_v1_frames_not_inferred_from_upstream(self):
        args = argparse.Namespace(project=None, board="waveshare-amoled-v1", backend="frames")
        with self.assertRaises(ValueError):
            petctl.select_target(petctl.catalog(), args)

    def test_dry_run_executes_nothing(self):
        with patch.object(petctl.subprocess, "run", side_effect=AssertionError("executed")):
            self.assertEqual(petctl.run_action(petctl.select(petctl.catalog(), "esp32-live2d"), "build", True), 0)

    def test_paths_cannot_escape_workspace(self):
        with self.assertRaises(ValueError):
            petctl.inside_root("../outside")

if __name__ == "__main__":
    unittest.main()
