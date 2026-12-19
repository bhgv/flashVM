# Copyright (c) 2026 bhgv
"""Verify first paint and native shutdown for installed AS2 and AS3 desktops.
Проверить первый кадр и штатный выход для установленных рабочих столов AS2 и AS3.
"""
import argparse
import os
from pathlib import Path
import signal
import subprocess
from tempfile import TemporaryDirectory

SCENE = """<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="600">
  <rect x="140" y="100" width="530" height="320" fill="#e18437"/>
</svg>
"""  # EN/RU: Distinct raster fixture / отличимая заливка для распознавания кадра.


# EN: Start the installed local pair in work and require SVG pixels and a clean exit.
# RU: Запустить установленную пару в work, проверить видимый SVG и выход.
def check_launch(args, work, assets, mode):
    environment = {
        **os.environ,
        "LD_PRELOAD": str(args.native_events),
        "XDG_RUNTIME_DIR": str(work),
        "FVM_IDE_CRASH_DIR": str(work / "reports"),
    }
    sidecar = assets / "desktop-view.swd"
    symbols = ("--symbols", sidecar) if assets == args.as2 and sidecar.is_file() else ()
    command = (args.disvm, "--styx-local-pair", args.player, mode, "--window", *symbols,
               "--", "--at", "/rpc", "--assets", assets, "--document", "/Scene.svg",
               "--", "--native-spawn", mode, assets / "desktop-paired.dis")
    if args.launcher:
        environment["DISVM_EXECUTABLE"] = str(args.disvm)
        environment["FLASHVM_STYX_PLAYER"] = str(args.player)
        command = (assets / "run-desktop-ide.sh", "--local-pair", mode, "--document", work / "Scene.svg")
    with subprocess.Popen(command, cwd=work, env=environment, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, text=True, start_new_session=True) as pair:
        try:
            report, _ = pair.communicate(timeout=20)
        except subprocess.TimeoutExpired as error:
            os.killpg(pair.pid, signal.SIGKILL)
            report, _ = pair.communicate()
            raise RuntimeError(f"{mode}: first SVG or clean shutdown timed out in {assets}\n{report}") from error
    expected = ("PASS installed SVG painted", "PASS MovieClip desktop: independent panes and acknowledged shutdown")
    if pair.returncode or not all(line in report.splitlines() for line in expected):
        raise RuntimeError(f"{mode}: installed view failed in {assets}\n{report}")


# EN: Repeat AS2, AS3 and the switch back to AS2 through the same compiled bootstrap.
# RU: Повторить запуск AS2, AS3 и возврат к AS2 через один скомпилированный загрузчик.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "as3", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--repeats", type=int, default=3, help="cold AS2/AS3/AS2 cycles per engine")
    parser.add_argument("--launcher", action="store_true", help="select local pair mode on each installed launcher")
    args = parser.parse_args()
    if args.repeats < 1:
        parser.error("--repeats must be positive")
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    for mode in ("--no-jit", "--jit"):
        for attempt in range(1, args.repeats + 1):
            with TemporaryDirectory(prefix="installed-svg-") as directory:
                work = Path(directory)
                scene = work / "Scene.svg"
                scene.write_bytes(SCENE.encode("utf-8"))
                for name, assets in (("AS2", args.as2), ("AS3", args.as3), ("AS2 return", args.as2)):
                    check_launch(args, work, assets, mode)
                    if scene.read_bytes() != SCENE.encode("utf-8"):
                        raise RuntimeError(f"{mode}: {name} changed the shared SVG while opening it")
                    print(f"PASS {mode}: {name} painted SVG and retired (cycle {attempt})", flush=True)


if __name__ == "__main__":
    main()
