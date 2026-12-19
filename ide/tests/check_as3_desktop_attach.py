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
from check_flash_debug_tasks import compile_task_fixture
from check_local_movie_debugger import task_source_pair

MARKERS = (
    "PASS AS3 attached to the separately mounted FlashVM",
    "PASS AS3 copied the unexecuted embedded source before Start",
    "PASS AS3 continued the attached FlashVM to its source breakpoint",
    "PASS AS3 selected the exact attached breakpoint line",
    "PASS AS3 cleared the attached breakpoint from embedded source",
    "PASS AS3 stepped the attached FlashVM to another source location",
    "PASS AS3 browsed a copied object in attached FlashVM Watch",
    "PASS AS3 read another page from the same attached stop",
    "PASS AS3 copied a binary value from the attached Watch",
    "PASS AS3 received the attached breakpoint condition refusal",
    "PASS AS3 set a breakpoint from the selected embedded source line",
    "PASS AS3 detached the FlashVM and returned to the desktop",
)  # EN/RU: Exact reports from native SDL replay / точные отчёты прогона SDL.
TASK_MARKERS = (
    "PASS AS3 selected an attached FlashVM worker",
    "PASS AS3 selected the running timeline while the attached worker remained stopped",
    "PASS AS3 recovered the attached worker stop and detached",
)
CLOSE_MARKERS = MARKERS[:7] + (
    "PASS native close queued with an attached Watch page request",
)


# EN: Build with Dis and run the attached workflow in both FlashVM and DisVM dispatch modes.
# RU: Собрать штатными средствами и проверить подключение в обоих режимах FlashVM и DisVM.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "limbo", "player", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    for name in ("as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve())
    scenarios = parser.add_mutually_exclusive_group()
    scenarios.add_argument("--tasks", action="store_true", help="attach to a linked SWF with an AS2 worker")
    scenarios.add_argument("--close-watch", action="store_true", help="request an attached Watch page and close the window")
    scenarios.add_argument("--close-breakpoint", action="store_true", help="close while installing a source breakpoint")
    parser.add_argument("--inspector-shelf", action="store_true", help="click the contextual debugger column instead of using inspector shortcuts")
    args = parser.parse_args()
    os.environ.pop("FVM_REPLAY_INSPECTOR_SHELF", None)
    if args.inspector_shelf:
        os.environ["FVM_REPLAY_INSPECTOR_SHELF"] = "1"
    if args.tasks and not all((args.as2, args.fir, args.swl)):
        parser.error("--tasks requires --as2, --fir and --swl")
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
        os.environ.pop("FVM_REPLAY_ATTACHED_TASKS", None)
        os.environ.pop("FVM_CLOSE_ATTACHED_WATCH", None)
        os.environ.pop("FVM_CLOSE_ATTACHED_POINT", None)
        if args.tasks:
            os.environ["FVM_REPLAY_ATTACHED_TASKS"] = "1"
        if args.close_watch:
            os.environ["FVM_CLOSE_ATTACHED_WATCH"] = "1"
        markers = TASK_MARKERS if args.tasks else CLOSE_MARKERS if args.close_watch else MARKERS
        if args.close_breakpoint:
            os.environ["FVM_CLOSE_ATTACHED_POINT"] = "1"
            markers = MARKERS[:9] + ("PASS native close queued with an attached breakpoint change",)
        for mode in ("--no-jit", "--jit"):
            work = root / mode[2:]
            assets = work / "assets"
            assets.mkdir(parents=True)
            copy2(module, work)
            for image in args.disvm.glob("*.dis"):
                copy2(image, assets / image.name)
            copytree(ROOT / "ide/assets/fonts", assets / "fonts")
            copy2(desktop, assets / desktop.name)
            if args.tasks:
                source = Path(__file__).with_name("flash-debug-tasks.as").read_text(encoding="utf-8")
                fixture = work / "one-worker.as"
                fixture.write_text(source.replace('debugWorkerB = spinner("worker-b");', ""), encoding="utf-8")
                compile_task_fixture(args, work, fixture)
                movie, symbols = task_source_pair(work / "tasks.swf", fixture)
                (work / "debug.swf").write_bytes(movie)
                (work / "debug.swd").write_bytes(symbols)
                (work / "check-tasks").touch()
            else:
                prepare_debug_pair(work, workspace_source=False, watch_fields=36)
                if args.close_watch:
                    (work / "close-watch").touch()
            run(args, work, mode, markers, module.name, args.native_events)


if __name__ == "__main__":
    main()
