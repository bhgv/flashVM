# Copyright (c) 2026 bhgv
"""Verify unsaved Dis includes, SWF output and state persistence in the paired IDE.
Проверить несохранённые include, вывод SWF и сохранение сеанса в парной IDE.
"""

import argparse
import os
from pathlib import Path
from shutil import copy2, copytree
from tempfile import TemporaryDirectory
from unittest.mock import patch
from urllib.parse import unquote

from check_paired_run_console import ROOT, build_movie, paired_exchange
from movie_tree_fixture import tree_source_pair

SOURCE = (
    'implement WorkspaceDebug;\ninclude "sys.m";\ninclude "values.m";\n'
    'WorkspaceDebug: module {init: fn();};\ninit()\n{\n'
    '    sys := load Sys Sys->PATH;\n    count := Seed;\n'
    + ("    # source viewport\n" * 36)
    + '    for (;;) {\n        sys->sleep(450);\n        sys->print("%d", count);\n    }\n}\n'
)  # Executable point at line 47, visible after scrolling.
ORIGINAL = "Seed: con 41;\n"  # Disk bytes must stay the same as the running value changes.
MARKER = "PASS Dis workspace includes, synchronized SWF, saved viewport and Apply rebuild"
DIAGNOSTIC_MARKER = "PASS unsaved Limbo include showed its diagnostic and F8 revisited the span"
REBUILD_MARKER = "PASS refused Dis rebuild marked the exact include and kept the previous stop"


# EN: Exercise both dispatch modes against the same paired presentation and local debug task.
# RU: Проверить оба режима исполнения с одним парным представлением и локальной задачей.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="dis-workspace-debug-") as directory:
        root = Path(directory)
        assets = root / "assets"
        assets.mkdir()
        for module in args.disvm.glob("*.dis"):
            copy2(module, assets / module.name)
        copytree(ROOT / "ide/assets/fonts", assets / "fonts")
        observers = tuple(Path(__file__).with_name(f"paired-dis-workspace-{part}.as")
                          for part in ("state", "reload", "run"))
        build_movie(assets / "desktop-view.swf", args.as2, args.fir, args.swl, observers, fps=10)
        for mode in ("--no-jit", "--jit"):
            work = root / mode[2:]
            work.mkdir()
            (work / "workspace_debug.b").write_text(SOURCE)
            (work / "values.m").write_text(ORIGINAL)
            (work / "display.swf").write_bytes(tree_source_pair(timeline=True)[0])
            inputs = {path.name: path.read_bytes() for path in work.iterdir()}

            # EN/RU: Open the real workspace source. / Открыть исходник рабочего пространства.
            def desktop(connection):
                return (args.disvm / "disvm", *connection, "--at", "/rpc", "--assets", assets, "--document",
                        "/workspace_debug.b", "--", "--native-spawn", mode, assets / "desktop-paired.dis")

            # EN/RU: Use the normal paired player's window owner. / Использовать штатного владельца окна плеера.
            def player(connection):
                return (args.player, *connection, mode, "--window")

            missing = str(root / "unavailable-temp")
            with patch.dict(os.environ, {"TMPDIR": missing, "TMP": missing, "TEMP": missing}):
                paired_exchange(work, player, desktop, "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                (DIAGNOSTIC_MARKER, REBUILD_MARKER, MARKER), timeout=55)
            state = (work / "dis.fvmdebug").read_text()
            point = "L|/workspace_debug.b|47|count >= 73"
            if not state.startswith("flashvm-debug-state 1\nK|dis\n") or point not in map(unquote, state.splitlines()):
                raise RuntimeError(f"{mode}: the saved Dis condition did not keep its source coordinate\n{state}")
            remaining = {path.name: path.read_bytes() for path in work.iterdir() if path.name != "dis.fvmdebug"}
            if remaining != inputs:
                raise RuntimeError(f"{mode}: the IDE wrote to the workspace during build or debug")
            print(f"{mode} {MARKER}", flush=True)


if __name__ == "__main__":
    main()
