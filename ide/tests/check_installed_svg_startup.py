# Copyright (c) 2026 bhgv
"""Verify first paint and native shutdown for installed AS2 and AS3 desktops.
Проверить первый кадр и штатный выход для установленных рабочих столов AS2 и AS3.
"""
import argparse
import math
import os
from pathlib import Path
import signal
import statistics
import subprocess
import time
from tempfile import TemporaryDirectory

SCENE = """<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="600">
  <rect x="140" y="100" width="530" height="320" fill="#e18437"/>
</svg>
"""  # EN/RU: Distinct raster fixture / отличимая заливка для распознавания кадра.


# EN: Compute the nearest-rank p95 of a nonempty series of millisecond durations.
# RU: Вычислить p95 по ближайшему рангу для непустой серии длительностей в миллисекундах.
def percentile(values):
    return sorted(values)[math.ceil(len(values) * 0.95) - 1]


# EN: Restrict the series to captures starting after the first SVG and before the last response.
# RU: Учитывать записи, начатые после первого кадра SVG и до последнего видимого ответа.
def measurement(report, start):
    rows = [line.split() for line in report.splitlines() if line.strip()]
    ready = [float(row[1]) for row in rows if row[0] == "SVG_FIRST"]
    inputs = [(float(row[1]), float(row[2]), int(row[3])) for row in rows if row[0] == "SVG_RESPONSE"]
    peaks = [(int(row[1]), int(row[2])) for row in rows if row[0] == "SVG_PEAK_KIB"]
    if len(ready) != 1 or len(inputs) != 32 or len(peaks) != 1 or min(peaks[0]) <= 0:
        raise RuntimeError(f"Incomplete wheel or RSS series\n{report}")
    frames = [float(row[2]) for row in rows if row[0] == "FVM_PAIRED_FRAME" and
              ready[0] <= float(row[1]) <= inputs[-1][0]]
    if len(frames) < len(inputs) or ready[0] < start:
        raise RuntimeError(f"Incomplete capture-to-present series ({len(frames)} frames)\n{report}")
    latency = [event[1] for event in inputs]
    if inputs[0][0] <= ready[0] or not all(math.isfinite(value) and value > 0 for value in frames + latency):
        raise RuntimeError("Invalid clock sample")
    for index in range(1, len(inputs)):
        previous, current = inputs[index - 1], inputs[index]
        if current[0] <= previous[0] or (current[2] - previous[2]) * (-1 if index % 2 else 1) <= 0:
            raise RuntimeError(f"Incorrect zoom response at step {index + 1}")
    return (f"startup_ms={ready[0] - start:.1f} input_median_ms={statistics.median(latency):.1f} "
            f"input_p95_ms={percentile(latency):.1f} frame_p95_ms={percentile(frames):.2f} "
            f"frames={len(frames)} flashvm_peak_KiB={peaks[0][0]} disvm_peak_KiB={peaks[0][1]}")


# EN: Start the installed local pair in work and require SVG pixels and a clean exit.
# RU: Запустить установленную пару в work, проверить видимый SVG и выход.
def check_launch(args, work, assets, mode):
    environment = {
        **os.environ,
        "LD_PRELOAD": str(args.native_events),
        "XDG_RUNTIME_DIR": os.environ.get("XDG_RUNTIME_DIR") or str(work),
        "FVM_IDE_CRASH_DIR": str(work / "reports"),
    }
    for key in ("FVM_INSTALLED_BURST", "FVM_INSTALLED_GESTURES", "FVM_INSTALLED_TIMING", "FVM_PAIRED_FRAME_TIMING"):
        environment.pop(key, None)
    environment.pop("FVM_INSTALLED_AS3", None)
    if assets == args.as3:
        environment["FVM_INSTALLED_AS3"] = "1"
    if args.measure:
        environment["FVM_INSTALLED_TIMING"] = "1"
        environment["FVM_PAIRED_FRAME_TIMING"] = "1"
    if args.gestures:
        environment["FVM_INSTALLED_GESTURES"] = "1"
        if assets == args.as3:
            environment["FVM_INSTALLED_BURST"] = "1"
    sidecar = assets / "desktop-view.swd"
    symbols = ("--symbols", sidecar) if assets == args.as2 and sidecar.is_file() else ()
    command = (args.disvm, "--styx-local-pair", args.player, mode, "--window", *symbols,
               "--", "--at", "/rpc", "--assets", assets, "--document", "/Scene.svg",
               "--", "--native-spawn", mode, assets / "desktop-paired.dis")
    if args.launcher:
        environment["DISVM_EXECUTABLE"] = str(args.disvm)
        environment["FLASHVM_STYX_PLAYER"] = str(args.player)
        # EN: Exercise the ordinary installed launcher and its explicit return path when both packages exist.
        # RU: В двойной установке проверить штатный загрузчик и явный возврат на AS2.
        dual = (args.as3 == args.as2.parent / "desktop-ide-as3"
                and not (args.as2 / "as2-only").is_file())
        launcher = args.as2 if dual else assets
        selection = ("--as2",) if dual and assets == args.as2 else ()
        command = (launcher / "run-desktop-ide.sh", *selection, "--local-pair", mode, "--document", work / "Scene.svg")
    start = time.monotonic_ns() / 1000000
    with subprocess.Popen(command, cwd=work, env=environment, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, text=True, start_new_session=True) as pair:
        try:
            report, _ = pair.communicate(timeout=args.timeout)
        except subprocess.TimeoutExpired as error:
            os.killpg(pair.pid, signal.SIGKILL)
            report, _ = pair.communicate()
            raise RuntimeError(f"{mode}: first SVG or clean shutdown timed out in {assets}\n{report}") from error
    expected = ("PASS installed SVG painted", "PASS MovieClip desktop: independent panes and acknowledged shutdown")
    if args.measure and assets == args.as3:
        expected += ("FVM_PAIRED_STRINGS traced",)
    if args.gestures:
        expected += ("PASS installed wheel and pinch round trips",)
        if assets == args.as3:
            expected += ("PASS AS3 wheel burst and reconciled scale",
                         "PASS AS3 pinched the SVG window and restored its original position and size")
    if pair.returncode or not all(line in report.splitlines() for line in expected):
        raise RuntimeError(f"{mode}: installed view failed in {assets}\n{report}")
    return measurement(report, start) if args.measure else ""


# EN: Repeat AS2, AS3 and the switch back to AS2 through the same compiled bootstrap.
# RU: Повторить запуск AS2, AS3 и возврат к AS2 через один скомпилированный загрузчик.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "as3", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--repeats", type=int, default=3, help="cold AS2/AS3/AS2 cycles per engine")
    parser.add_argument("--launcher", action="store_true", help="select local pair mode on each installed launcher")
    replay = parser.add_mutually_exclusive_group()
    replay.add_argument("--measure", action="store_true", help="measure 32 wheel responses, frames and RSS on Linux")
    replay.add_argument("--gestures", action="store_true", help="require visible wheel and pinch round trips")
    parser.add_argument("--timeout", type=int, help="seconds per launch, 180 for timings or 20 otherwise")
    args = parser.parse_args()
    if args.measure and not args.launcher:
        parser.error("--measure requires --launcher for installed package timings")
    if args.timeout is None:
        args.timeout = 180 if args.measure else 20
    if args.timeout < 1:
        parser.error("--timeout must be positive")
    if args.repeats < 1:
        parser.error("--repeats must be positive")
    for assets, version in ((args.as2, 8), (args.as3, 9)):
        with (assets / "desktop-view.swf").open("rb") as movie:
            header = movie.read(4)
        if len(header) != 4 or header[:3] not in (b"FWS", b"CWS") or header[3] != version:
            parser.error(f"expected SWF {version} in {assets}")
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    for mode in ("--no-jit", "--jit"):
        for attempt in range(1, args.repeats + 1):
            with TemporaryDirectory(prefix="installed-svg-") as directory:
                work = Path(directory)
                scene = work / "Scene.svg"
                scene.write_bytes(SCENE.encode("utf-8"))
                for name, assets in (("AS2", args.as2), ("AS3", args.as3), ("AS2 return", args.as2)):
                    metrics = check_launch(args, work, assets, mode)
                    if scene.read_bytes() != SCENE.encode("utf-8"):
                        raise RuntimeError(f"{mode}: {name} changed the shared SVG while opening it")
                    if args.measure:
                        print(f"PASS {mode}: {name} wheel replay (cycle {attempt}) {metrics}", flush=True)
                        continue
                    action = "zoomed SVG by wheel and touch" if args.gestures else "painted SVG"
                    print(f"PASS {mode}: {name} {action} and retired (cycle {attempt})", flush=True)


if __name__ == "__main__":
    main()
