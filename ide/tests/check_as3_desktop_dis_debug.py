# Copyright (c) 2026 bhgv
"""Exercise the AS3 desktop's local Dis debugger with SDL input.
Проверить локальный отладчик Dis из AS3 с вводом SDL.
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from check_as3_desktop_open import ROOT, paired_exchange

PROGRAM = r"""implement Probe;
include "sys.m";
Probe: module { init: fn(); };
init()
{
    sys := load Sys Sys->PATH;
    count := 41;
    count++;
    sys->print("%d\n", count);
    sys->sleep(2000);
}
"""  # EN/RU: Distinct source locations for one live Dis task / разные позиции исполняемой задачи Dis.

WATCH = r"""implement Probe;
include "sys.m";
Probe: module { init: fn(); };
init()
{
    count := 41;
    sys := load Sys Sys->PATH;
    count++;
    sys->print("%d\n", count);
    sys->sleep(350);
}
"""  # EN/RU: Advance past an assignment using the edited value / выполнить присваивание с изменённым значением.

PAGES = r"""implement Probe;
include "sys.m";
Probe: module { init: fn(); };
init()
{
    items := array[56] of int;
    items[47] = items[55] = 77;
    sys := load Sys Sys->PATH;
    sys->print("%d\n", items[47]);
    sys->sleep(350);
}
"""  # EN/RU: Distinguishable element beyond the initial copy / отличимый элемент за пределами исходной копии.


# EN: Build the AS3 presentation and step a real Dis task in both VM modes.
# RU: Собрать представление AS3 и выполнить шаг реальной задачи Dis в обоих режимах.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    scenarios = parser.add_mutually_exclusive_group()
    scenarios.add_argument("--watch", action="store_true", help="compare and edit a scalar in a retained Dis frame")
    scenarios.add_argument("--watch-pages", action="store_true", help="read and replay pages of a retained Dis array")
    scenarios.add_argument("--close-watch", action="store_true", help="request a Watch page and close the native window")
    scenarios.add_argument("--restart-watch", action="store_true", help="restart and stop with a Watch page in flight")
    scenarios.add_argument("--stop-edit", action="store_true", help="stop with a scalar Watch write in flight")
    scenarios.add_argument("--close-edit", action="store_true", help="close the desktop during a scalar Watch write")
    scenarios.add_argument("--restart-edit", action="store_true", help="restart and inspect a fresh scalar during a write")
    parser.add_argument("--formats", action="store_true", help="check numerical formats and clipboard with --watch")
    parser.add_argument("--inspector-shelf", action="store_true", help="click the contextual debugger column instead of using inspector shortcuts")
    parser.add_argument("--editor-debug-bar", action="store_true", help="click Debug and Step Into in the ordinary editor")
    parser.add_argument("--assets", type=lambda path: Path(path).resolve(),
                        help="run the installed AS3 desktop instead of staging a fresh view")
    parser.add_argument("--timeout", type=int, default=25, help="seconds for each native replay")
    args = parser.parse_args()
    if args.formats and not args.watch:
        parser.error("--formats requires --watch")
    os.environ.pop("FVM_REPLAY_INSPECTOR_SHELF", None)
    if args.inspector_shelf:
        os.environ["FVM_REPLAY_INSPECTOR_SHELF"] = "1"
        os.environ["FVM_IDE_LANGUAGE"] = "en"
    os.environ.pop("FVM_REPLAY_EDITOR_DEBUG_BAR", None)
    if args.editor_debug_bar:
        os.environ["FVM_REPLAY_EDITOR_DEBUG_BAR"] = "1"
        os.environ["FVM_REPLAY_DIS_DIRECT_SOURCE"] = "1"
    editing = args.watch or args.stop_edit or args.close_edit or args.restart_edit
    program, scenario = PROGRAM, ()
    if editing:
        program, scenario = WATCH, ("FVM_PAIRED_TEST_DIS_WATCH=edit",)
        if args.formats:
            scenario += ("FVM_REPLAY_DIS_FORMAT=1",)
        if args.stop_edit:
            scenario += ("FVM_STOP_DURING_WATCH_EDIT=1",)
        if args.close_edit:
            scenario += ("FVM_CLOSE_DURING_WATCH_EDIT=1",)
        if args.restart_edit:
            scenario += ("FVM_RESTART_DURING_WATCH_EDIT=1",)
    if args.watch_pages or args.close_watch or args.restart_watch:
        program, scenario = PAGES, ("FVM_PAIRED_TEST_DIS_WATCH=pages",)
        if args.watch_pages:
            scenario += ("FVM_REPLAY_DIS_DIRECT_SOURCE=1",)
        if args.close_watch:
            scenario += ("FVM_CLOSE_DURING_WATCH=1",)
        if args.restart_watch:
            scenario += ("FVM_RESTART_DURING_WATCH=1",)
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="paired-as3-dis-debug-") as directory:
        root = Path(directory)
        assets = args.assets
        if assets is None:
            assets = root / "assets"
            assets.mkdir()
            for module in args.disvm.parent.glob("*.dis"):
                shutil.copyfile(module, assets / module.name)
            shutil.copytree(ROOT / "ide/assets/fonts", assets / "fonts")
            subprocess.run((sys.executable, ROOT / "ide/build_as3_view.py", assets / "desktop-view.swf",
                            "--disvm", args.disvm), check=True, timeout=30)
        for required in ("desktop-paired.dis", "desktop-view.swf"):
            if not (assets / required).is_file():
                parser.error(f"missing desktop asset: {assets / required}")
        for mode in ("--no-jit", "--jit"):
            workspace = root / mode[2:]
            workspace.mkdir()
            source = workspace / "probe.b"
            source.write_bytes(program.encode())

            def desktop(connection):
                document = ("--document", "/probe.b") if args.watch_pages or args.editor_debug_bar else ()
                return (args.disvm, *connection, "--at", "/rpc", "--assets", assets, *document, "--",
                        "--native-spawn", mode, assets / "desktop-paired.dis")

            def player(connection):
                return ("env", "LD_PRELOAD=" + str(args.native_events),
                        *scenario, args.player, *connection, mode, "--window")

            if editing:
                markers = ("PASS AS3 opened the retained Dis Watch graph", "PASS AS3 received a typed Dis Watch refusal")
                if args.formats:
                    markers += ("PASS AS3 formatted and copied a Dis scalar and its path",)
                if args.close_edit:
                    markers += ("PASS native close queued with a Dis scalar write",)
                elif args.restart_edit:
                    markers += ("PASS Restart clicked with a retained Dis scalar write queued",
                                "PASS restarted Dis task initialized its own Watch scalar")
                elif args.stop_edit:
                    markers += ("PASS Stop clicked with a retained Dis scalar write queued",
                                "PASS local Dis retired after the queued write and Stop")
                else:
                    markers += ("PASS AS3 read back the edited Dis scalar from Watch",
                                "PASS AS3 stepped over an increment using the edited Dis scalar")
                    if args.formats:
                        markers += ("PASS AS3 recomputed a retained Watch expression",
                                    "PASS AS3 followed a pinned Dis path and copied its previous scalar")
                paired_exchange(workspace, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                markers, timeout=args.timeout)
                if source.read_bytes() != program.encode():
                    raise RuntimeError(f"{mode}: the debugger modified workspace source during the Watch edit")
                print(f"PASS {mode}: {markers[-1][5:]}", flush=True)
                continue

            if args.close_watch:
                paired_exchange(workspace, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS native close queued with a page request at a retained Dis stop",), timeout=args.timeout)
                if source.read_bytes() != program.encode():
                    raise RuntimeError(f"{mode}: desktop close changed the workspace source")
                print(f"PASS {mode}: native close during the Dis Watch page request", flush=True)
                continue

            if args.restart_watch:
                paired_exchange(workspace, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS Restart clicked with a retained Dis Watch page request",
                                 "PASS local Dis reached a fresh entry stop after the Watch request",
                                 "PASS Stop clicked with a Dis Watch page request in the new task",
                                 "PASS local Dis detached after the queued Stop"), timeout=30)
                if source.read_bytes() != program.encode():
                    raise RuntimeError(f"{mode}: debugger changed the workspace source during restart")
                print(f"PASS {mode}: visible Restart and Stop wait for the pending Dis Watch page", flush=True)
                continue

            if args.watch_pages:
                paired_exchange(workspace, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS AS3 traversed incoming and outgoing Watch links",
                                 "PASS AS3 opened the first copied Dis array rows",
                                 "PASS AS3 formula fetched the missing array page",
                                 "PASS AS3 appended consecutive pages to the retained Dis array",
                                 "PASS AS3 restored queried Dis array pages at the next retained stop"), timeout=args.timeout)
                if source.read_bytes() != program.encode():
                    raise RuntimeError(f"{mode}: debugger changed the workspace source while paging")
                print(f"PASS {mode}: Dis array pages extend the original graph and survive a step", flush=True)
                continue

            markers = ("PASS AS3 started a local Dis task and reached a retained stop",
                       "PASS AS3 stepped to a new Dis location",
                       "PASS AS3 stopped the attached Dis debugger")
            if args.editor_debug_bar:
                markers += ("PASS AS3 clicked Debug in the ordinary source editor",
                            "PASS AS3 clicked Step Into in the ordinary source editor",
                            "PASS AS3 opened Watch from the ordinary source editor")
            else:
                markers += ("PASS AS3 continued to the conditional Dis breakpoint",
                            "PASS AS3 restarted the local Dis task and reached a new retained stop")
            paired_exchange(workspace, player, desktop,
                            "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                            markers, timeout=args.timeout)
            if source.read_bytes() != PROGRAM.encode():
                raise RuntimeError(f"{mode}: debugger changed the workspace source")
            print(f"PASS {mode}: local Dis editor debug controls" if args.editor_debug_bar else
                  f"PASS {mode}: local Dis debugger start, step, restart, stop and shutdown", flush=True)


if __name__ == "__main__":
    main()
