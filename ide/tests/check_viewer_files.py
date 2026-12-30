#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Exercise the actual VFS file service under DisVM / Проверить службу VFS под DisVM."""
import argparse
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory


# EN: Stage the shipped models and verify read-only access from both DisVM execution modes.
# RU: Подготовить штатные модели и проверить чтение в обоих режимах исполнения DisVM.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--disvm", type=Path, required=True)
    parser.add_argument("--limbo", type=Path, required=True)
    options = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    runtime = options.disvm.resolve()
    with TemporaryDirectory(prefix="viewer-files-") as tmp:
        base = Path(tmp)
        models = base / "models"
        models.mkdir()
        for filename in ("woman.smd", "brilliant.stl", "boat.obj"):
            shutil.copyfile(root / "ide/as3/models" / filename, models / filename)
        (models / "space name.obj").write_text("v 0 0 0\n")
        (models / "bad.txt").write_bytes(b"\xff")
        (models / "large.txt").write_bytes(b"x" * 131073)
        (models / "child").mkdir()
        for i in range(8):
            (models / ("entry" + str(i))).touch()
        shutil.copyfile(runtime.with_name("idefileops.dis"), base / "idefileops.dis")
        source = base / "viewer-files.b"
        source.write_text((root / "ide/dis/tests/viewer-files.b").read_text().replace(
            "@MODEL_DIR@", models.as_posix()))
        module = base / "viewer-files.dis"
        subprocess.run([options.limbo.resolve(), "-I", root / "disVM/upstream/module",
                        "-I", root / "ide/dis/bridge", "-I", root / "ide/dis/app",
                        "-o", module, source], check=True)
        for mode in ("--no-jit", "--jit"):
            subprocess.run([runtime, mode, module], cwd=base, check=True, timeout=60)

if __name__ == "__main__":
    main()
