# Copyright (c) 2027 bhgv
"""Exercise the actual SWF dialog against a deterministic channel peer.
Проверить штатный диалог SWF с детерминированными ответами по каналу.
"""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from check_rig3d import stage


# EN: Substitute only the test entry point and the service peer in a temporary project.
# RU: В копии проекта заменить только точку входа и ответную сторону службы.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--disvm", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    parser.add_argument("--font", type=Path, required=True)
    args = parser.parse_args()
    tests = Path(__file__).resolve().parent
    with TemporaryDirectory(prefix="viewer-dialog-") as directory:
        root = Path(directory)
        stage(tests, root, "viewer-dialog")
        shutil.copyfile(tests / "viewer-dialog/WorkspaceFileJob.as3", root / "as3/WorkspaceFileJob.as3")
        movie = root / "probe.swf"
        subprocess.run([sys.executable, root / "build_as3_view.py", movie,
                        "--disvm", args.disvm.resolve()], check=True)
        subprocess.run([args.runner.resolve(), "--reference-font", movie,
                        tests / "viewer-dialog/expected.trace.txt", "1", args.font.resolve()], check=True, timeout=120)


if __name__ == "__main__":
    main()
