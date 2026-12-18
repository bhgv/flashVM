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


# EN: Build the AS3 presentation and step a real Dis task in both VM modes.
# RU: Собрать представление AS3 и выполнить шаг реальной задачи Dis в обоих режимах.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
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
            source.write_bytes(PROGRAM.encode())

            def desktop(connection):
                return (args.disvm, *connection, "--at", "/rpc", "--assets", assets, "--",
                        "--native-spawn", mode, assets / "desktop-paired.dis")

            def player(connection):
                return ("env", "LD_PRELOAD=" + str(args.native_events),
                        args.player, *connection, mode, "--window")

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
