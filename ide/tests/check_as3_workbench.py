# Copyright (c) 2026 bhgv
"""Replay source diagnostics, Watch and breakpoint navigation in the installed IDE.
Проверить диагностику исходника, Watch и переход по точке в установленной IDE.
"""
import argparse
import os
from pathlib import Path
import shlex
import signal
import subprocess
from tempfile import TemporaryDirectory

from check_as3_desktop_camera import MIXED_KEYS


# EN: Require visible receipts, exact copied text, and an acknowledged shutdown.
# RU: Проверить видимые подтверждения, точную копию текста и нормальное завершение.
def replay(out, native_events, work, mode, scenario, timeout):
    work.mkdir()
    scene = MIXED_KEYS
    if scenario == "diagnostic":
        source = "trace(1);\ntrace( + );"
        scene = scene.replace("N|3|Arrival", f"J|1|{source.encode().hex()}\nN|3|Arrival")
    path = work / "Scene.svg"
    path.write_bytes(scene.encode())
    assets = out / "desktop-ide-as3"
    command = (out / "disvm-runtime/disvm", "--styx-local-pair", out / "flashvm/flashvm_styx_player",
               mode, "--window", "--", "--at", "/rpc", "--assets", assets, "--document", "/Scene.svg",
               "--", "--native-spawn", mode, assets / "desktop-paired.dis")
    env = dict(os.environ, LD_PRELOAD=str(native_events), SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
    env["FVM_REPLAY_WORKBENCH"] = scenario
    with subprocess.Popen(command, cwd=work, env=env, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, start_new_session=True, text=True) as process:
        try:
            report, _ = process.communicate(timeout=timeout)
        except subprocess.TimeoutExpired:
            os.killpg(process.pid, signal.SIGKILL)
            report, _ = process.communicate()
            raise RuntimeError(f"{mode} workbench replay timed out\n{report}") from None
    markers = {
        "diagnostic": ("PASS source for failed scene opened with the painted diagnostic",),
        "debug": ("PASS bound script right click pinned exact name",
                  "PASS listed breakpoint reopened its exact source line"),
        "scene": ("PASS right shelf opened the scene timeline",
                  "PASS right shelf opened the MovieClip library"),
    }[scenario]
    if (process.returncode or "independent panes and acknowledged shutdown" not in report or
            any(marker not in report for marker in markers)):
        raise RuntimeError(report)
    if path.read_bytes() != scene.encode():
        raise RuntimeError("The workbench replay changed the SVG on disk")
    for marker in markers:
        print(f"PASS {mode} {marker[5:]}", flush=True)


# EN: Build the native SDL input driver and exercise both execution modes.
# RU: Собрать нативный драйвер ввода SDL и проверить оба режима исполнения.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    parser.add_argument("--timeout", type=int, default=45)
    args = parser.parse_args()
    with TemporaryDirectory(prefix="desktop-workbench-") as directory:
        root = Path(directory)
        probe = root / "workbench.so"
        flags = shlex.split(subprocess.check_output(("sdl2-config", "--cflags"), text=True))
        source = Path(__file__).with_name("paired-sdl-as3-workbench.c")
        subprocess.run(["cc", "-std=c99", "-shared", "-fPIC", *flags, source, "-o", probe, "-ldl"], check=True)
        for mode in ("--no-jit", "--jit"):
            for name in ("scene", "debug", "diagnostic"):
                replay(args.out.resolve(), probe, root / (name + mode), mode, name, args.timeout)


if __name__ == "__main__":
    main()
