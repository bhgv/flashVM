# Copyright (c) 2026 bhgv
"""Attach the AS3 desktop to a separate FlashVM through the real Dis debugger.
Подключить рабочий стол AS3 к отдельной FlashVM через штатный отладчик Dis.
"""
import argparse
import os
from pathlib import Path
from shutil import copy2, copytree
import subprocess
import sys
from tempfile import TemporaryDirectory

from check_attached_catalog import ROOT, prepare_debug_pair, run

MARKERS = (
    "PASS AS3 attached to the separately mounted FlashVM",
    "PASS AS3 copied the unexecuted embedded source before Start",
    "PASS AS3 continued the attached FlashVM to its source breakpoint",
    "PASS AS3 selected the exact attached breakpoint line",
    "PASS AS3 stepped the attached FlashVM to another source location",
    "PASS AS3 detached the FlashVM and returned to the desktop",
)  # EN/RU: Exact reports from native SDL replay / точные отчёты прогона SDL.


# EN: Build with Dis and run the attached workflow in both FlashVM and DisVM dispatch modes.
# RU: Собрать штатными средствами и проверить подключение в обоих режимах FlashVM и DisVM.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "limbo", "player", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="paired-as3-attach-") as directory:
        root = Path(directory)
        module = root / "attached-ui-desktop.dis"
        subprocess.run([args.limbo, "-I", ROOT / "disVM/upstream/module", "-o", module,
                        ROOT / "ide/dis/tests/attached_ui_desktop.b"], check=True, timeout=15)
        desktop = root / "desktop-view.swf"
        subprocess.run([sys.executable, ROOT / "ide/build_as3_view.py", desktop,
                        "--disvm", args.disvm / "disvm"], check=True, timeout=30)
        for mode in ("--no-jit", "--jit"):
            work = root / mode[2:]
            assets = work / "assets"
            assets.mkdir(parents=True)
            copy2(module, work)
            for image in args.disvm.glob("*.dis"):
                copy2(image, assets / image.name)
            copytree(ROOT / "ide/assets/fonts", assets / "fonts")
            copy2(desktop, assets / desktop.name)
            prepare_debug_pair(work, workspace_source=False)
            run(args, work, mode, MARKERS, module.name, args.native_events)


if __name__ == "__main__":
    main()
