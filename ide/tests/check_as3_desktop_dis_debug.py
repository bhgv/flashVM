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


# EN: Build the AS3 presentation and step a real Dis task in both VM modes.
# RU: Собрать представление AS3 и выполнить шаг реальной задачи Dis в обоих режимах.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--watch", action="store_true", help="compare and edit a scalar in a retained Dis frame")
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="paired-as3-dis-debug-") as directory:
        root = Path(directory)
        assets = root / "assets"
        assets.mkdir()
        for module in args.disvm.parent.glob("*.dis"):
            shutil.copyfile(module, assets / module.name)
        shutil.copytree(ROOT / "ide/assets/fonts", assets / "fonts")
        subprocess.run((sys.executable, ROOT / "ide/build_as3_view.py", assets / "desktop-view.swf",
                        "--disvm", args.disvm), check=True, timeout=30)
        for mode in ("--no-jit", "--jit"):
            workspace = root / mode[2:]
            workspace.mkdir()
            source = workspace / "probe.b"
            program = WATCH if args.watch else PROGRAM
            source.write_bytes(program.encode())

            def desktop(connection):
                return (args.disvm, *connection, "--at", "/rpc", "--assets", assets, "--",
                        "--native-spawn", mode, assets / "desktop-paired.dis")

            def player(connection):
                scenario = ("FVM_PAIRED_TEST_DIS_WATCH=1",) if args.watch else ()
                return ("env", "LD_PRELOAD=" + str(args.native_events),
                        *scenario, args.player, *connection, mode, "--window")

            if args.watch:
                paired_exchange(workspace, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS AS3 opened the retained Dis Watch graph",
                                 "PASS AS3 received a typed Dis Watch refusal",
                                 "PASS AS3 read back the edited Dis scalar from Watch",
                                 "PASS AS3 stepped over an increment using the edited Dis scalar"), timeout=25)
                if source.read_bytes() != program.encode():
                    raise RuntimeError(f"{mode}: the debugger modified workspace source during the Watch edit")
                print(f"PASS {mode}: typed Dis Watch edit was used by the resumed task", flush=True)
                continue

            paired_exchange(workspace, player, desktop,
                            "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                            ("PASS AS3 started a local Dis task and reached a retained stop",
                             "PASS AS3 stepped to a new Dis location",
                             "PASS AS3 restarted the local Dis task and reached a new retained stop",
                             "PASS AS3 stopped the attached Dis debugger"),
                            timeout=25)
            if source.read_bytes() != PROGRAM.encode():
                raise RuntimeError(f"{mode}: debugger changed the workspace source")
            print(f"PASS {mode}: local Dis debugger start, step, restart, stop and shutdown", flush=True)


if __name__ == "__main__":
    main()
