# Copyright (c) 2026 bhgv
"""Compile the production IDE viewer and replay rig gestures with the headless FlashVM host.
Собрать штатный просмотрщик и проверить управление ригом на хосте FlashVM без окна.
"""
import argparse
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

from check_rig3d import stage


# EN: Stage and compile a temporary SWF. The runner receives a prepared Mono font and the movie.
# RU: Собрать временный SWF. Передать проверяющей программе подготовленный шрифт Mono и ролик.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--disvm", type=Path, required=True, help="Compiler-enabled DisVM with desktop-as3-build.dis")
    parser.add_argument("--runner", type=Path, required=True, help="flashvm_tests_avm2_viewer_rig executable")
    parser.add_argument("--font", type=Path, required=True, help="Prepared Mono font for the IDE controls")
    rendering = parser.add_mutually_exclusive_group()
    rendering.add_argument("--series", action="store_true", help="Measure 24 time steps and 24 wrist moves per engine on CPU")
    rendering.add_argument("--gles", action="store_true", help="Require a GLES renderer, including software drivers")
    args = parser.parse_args()
    with TemporaryDirectory(prefix="viewer-rig-") as directory:
        root = Path(directory)
        stage(Path(__file__).resolve().parent, root, "viewer-rig")
        movie = root / "probe.swf"
        subprocess.run([sys.executable, root / "build_as3_view.py", movie,
                        "--disvm", args.disvm.resolve(), "--embed-viewer-fixtures"], check=True)
        mode = "--rig-gl" if args.gles else "--rig-series" if args.series else "--rig"
        subprocess.run([args.runner.resolve(), mode, args.font.resolve(), movie], check=True, timeout=180)


if __name__ == "__main__":
    main()
