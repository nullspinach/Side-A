"""Build host checks in a temporary directory. No board or ESP-IDF required."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
MAIN = ROOT / "firmware/main"
RENDERER = [MAIN / n for n in ("art.c", "buddy.c", "buddy_pack.c")]


def run(*args, **kwargs):
    return subprocess.run(args, check=True, cwd=ROOT, **kwargs)


def main(build):
    def compile_test(name, *deps):
        exe = build / (name + (".exe" if os.name == "nt" else ""))
        run(os.getenv("CC", "gcc"), "-O2", "-DHOST", "-Itests", "-Ifirmware/main",
            f"tests/{name}.c", *deps, "-lm", "-o", exe)
        return exe

    run(compile_test("audio", "-ftrapv"))
    detector = compile_test("beats", MAIN / "sound.c")
    for bpm in range(80, 181, 20):
        run(detector, str(bpm))
    for test in ("boot", "colors"):
        run(compile_test(test, *RENDERER), stdout=subprocess.DEVNULL)
    names = run(compile_test("proof", *RENDERER), stdout=subprocess.PIPE).stdout
    assert names.decode().splitlines() == (ROOT / "docs/Performances.txt").read_text().splitlines()
    run(sys.executable, "tools/generate_moves.py", build)
    run(sys.executable, "tools/palettes.py", build / "palettes.inc", stdout=subprocess.DEVNULL)
    for table in ("performance_frames.inc", "performance_names.inc", "palettes.inc"):
        if (build / table).read_text() != (MAIN / table).read_text():
            raise SystemExit(f"Generated file has changed: {table}")
    print("Boot, performance index and generated tables passed.")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as directory:
        main(Path(directory))
