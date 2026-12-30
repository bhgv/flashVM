# Copyright (c) 2026 bhgv
"""Exercise the AS3 SMD reader in both compiler modes and both FlashVM engines.
Проверить разбор SMD в AS3 в обоих режимах компиляции и исполнения FlashVM.
"""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory


# EN: Substitute a test entry document in an isolated copy of the real viewer project.
# RU: Подменить точку входа тестовым документом в отдельной копии проекта просмотрщика.
def stage(tests, root, entry):
    shutil.copytree(tests.parent / "as3", root / "as3")
    shutil.copyfile(tests / entry / "DesktopView.as3", root / "as3/DesktopView.as3")
    for name in ("build_as3_view.py", "build_tutorials.py", "assets/fvm-welcome.svg", "assets/vector-tools.svg",
                 "as2/desktop-paired-svg-toolbar-icons.as"):
        (root / name).parent.mkdir(exist_ok=True)
        shutil.copyfile(tests.parent / name, root / name)


# EN: Stage the test document in a temporary project and verify each compiled SWF against the oracle.
# RU: Подготовить тестовый документ во временном проекте и сверить каждый SWF с эталоном.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--disvm", type=Path, required=True, help="Compiler-enabled DisVM with desktop-as3-build.dis")
    parser.add_argument("--runner", type=Path, required=True, help="flashvm_tests_avm2_timeline executable")
    args = parser.parse_args()
    tests = Path(__file__).resolve().parent
    with TemporaryDirectory(prefix="rig3d-") as directory:
        root = Path(directory)
        stage(tests, root, "rig3d")
        movie = root / "probe.swf"
        for extra in ([], ["--no-jit"]):
            subprocess.run([sys.executable, root / "build_as3_view.py", movie,
                            "--disvm", args.disvm.resolve(), "--embed-viewer-fixtures", *extra], check=True)
            subprocess.run([args.runner.resolve(), "--reference", movie,
                            tests / "rig3d/expected.trace.txt", "1"], check=True, timeout=120)


if __name__ == "__main__":
    main()
