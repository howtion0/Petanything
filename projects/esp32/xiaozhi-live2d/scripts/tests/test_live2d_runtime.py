"""Run the production cancellation/envelope helpers without ESP-IDF hardware."""

from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


class Live2dRuntimeTests(unittest.TestCase):
    def test_cancelled_callbacks_and_pcm_envelope(self):
        compiler = shutil.which("c++") or shutil.which("clang++") or shutil.which("g++")
        if not compiler:
            self.skipTest("A host C++17 compiler is required")
        root = Path(__file__).resolve().parents[2]
        with tempfile.TemporaryDirectory(prefix="live2d-runtime-test-") as directory:
            executable = Path(directory) / "runtime-test"
            subprocess.run(
                [compiler, "-std=c++17", "-pthread", "-Wall", "-Wextra", "-Werror",
                 "-I", str(root / "main"),
                 str(root / "scripts/tests/live2d_runtime_test.cc"), "-o", str(executable)],
                check=True, capture_output=True, text=True,
            )
            subprocess.run([str(executable)], check=True, timeout=10)


if __name__ == "__main__":
    unittest.main()
