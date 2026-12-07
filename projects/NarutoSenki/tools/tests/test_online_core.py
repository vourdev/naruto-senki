"""Online Battle core (Classes/Online/{Core,Proto,Net,Session}): C++ unit tests.

The core has no cocos2d dependency, so it is compiled with the host clang++ together with
tools/tests/online/*.cpp and run here. Skipped when clang++ is not installed.

Run:  python3 -m unittest discover -s tools/tests -v      (from projects/NarutoSenki)
"""
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

PROJECT = Path(__file__).resolve().parent.parent.parent
CORE_DIRS = ("Core", "Proto", "Net", "Session", "Battle")


@unittest.skipUnless(shutil.which("clang++"), "clang++ not installed")
class OnlineCoreTest(unittest.TestCase):
    def test_online_core_cpp_suite(self):
        sources = sorted((PROJECT / "tools" / "tests" / "online").glob("*.cpp"))
        for d in CORE_DIRS:
            sources += sorted((PROJECT / "Classes" / "Online" / d).glob("*.cpp"))
        # Dependency-free QR encoder used by the Wi-Fi hotspot lobby.
        sources.append(PROJECT / "Classes" / "Utils" / "QrCode.cpp")
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "online_tests"
            build = subprocess.run(
                ["clang++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-O1", "-I", str(PROJECT / "Classes"),
                 "-o", str(exe), *map(str, sources)],
                capture_output=True, text=True)
            self.assertEqual(build.returncode, 0, "compile failed:\n" + build.stderr[-4000:])
            run = subprocess.run([str(exe)], capture_output=True, text=True, timeout=180)
            print(run.stdout)
            self.assertEqual(run.returncode, 0, "C++ tests failed:\n" + run.stdout[-4000:] + run.stderr[-2000:])


if __name__ == "__main__":
    unittest.main()
