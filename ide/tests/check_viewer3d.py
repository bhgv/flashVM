# Copyright (c) 2026 bhgv
"""Compile the real AS3 model code and compare FlashVM traces in both engines.
Собрать рабочий код моделей AS3 и сверить вывод обоих движков FlashVM.
"""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory


# EN: Substitute only the test entry point in a private desktop staging tree. Compare both builds.
# RU: Заменить лишь тестовую точку входа в отдельной копии IDE. Сопоставить результаты сборок.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--disvm", type=Path, required=True, help="Compiler-enabled DisVM with desktop-as3-build.dis")
    parser.add_argument("--runner", type=Path, required=True, help="flashvm_tests_avm2_timeline executable")
    parser.add_argument("--font", type=Path, required=True, help="Prepared Mono font for real viewer controls")
    args = parser.parse_args()
    tests = Path(__file__).resolve().parent
    with TemporaryDirectory(prefix="viewer3d-") as directory:
        root = Path(directory)
        for name in ("build_as3_view.py", "build_tutorials.py"):
            shutil.copyfile(tests.parent / name, root / name)
        shutil.copytree(tests.parent / "as3", root / "as3")
        shutil.copyfile(tests / "viewer3d/DesktopView.as3", root / "as3/DesktopView.as3")
        for asset in ("assets/fvm-welcome.svg", "assets/vector-tools.svg", "as2/desktop-paired-svg-toolbar-icons.as"):
            (root / asset).parent.mkdir(exist_ok=True)
            shutil.copyfile(tests.parent / asset, root / asset)
        movie = root / "probe.swf"
        for extra in ([], ["--no-jit"]):
            subprocess.run([sys.executable, root / "build_as3_view.py", movie,
                            "--disvm", args.disvm.resolve(), "--embed-viewer-fixtures", *extra], check=True)
            subprocess.run([args.runner.resolve(), "--reference-font", movie,
                            tests / "viewer3d/expected.trace.txt", "1", args.font.resolve()], check=True, timeout=90)


if __name__ == "__main__":
    main()
